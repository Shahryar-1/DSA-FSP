# Real TCP tests. Start only our own process; refuse to reuse an occupied port.
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
Push-Location $projectRoot
$server = $null
$script:checks = 0
function Check($condition, [string]$description) {
    if (-not $condition) { throw "FAIL: $description" }
    $script:checks++
    Write-Output "PASS: $description"
}
function RawRequest([string]$wire) {
    $client = New-Object System.Net.Sockets.TcpClient
    try {
        $client.Connect('127.0.0.1', 8080)
        $stream = $client.GetStream()
        $stream.ReadTimeout = 6000
        $stream.WriteTimeout = 6000
        $bytes = [Text.Encoding]::UTF8.GetBytes($wire)
        $stream.Write($bytes, 0, $bytes.Length)
        $memory = New-Object System.IO.MemoryStream
        try {
            $buffer = New-Object byte[] 4096
            while (($count = $stream.Read($buffer, 0, $buffer.Length)) -gt 0) {
                $memory.Write($buffer, 0, $count)
                $received = [Text.Encoding]::UTF8.GetString($memory.ToArray())
                $headerEnd = $received.IndexOf("`r`n`r`n")
                if ($headerEnd -ge 0 -and $received.Substring(0,$headerEnd) -match '(?im)^Content-Length: (\d+)\r?$') {
                    if ($memory.Length -ge $headerEnd + 4 + [int]$Matches[1]) { break }
                }
            }
            $text = [Text.Encoding]::UTF8.GetString($memory.ToArray())
        } finally { $memory.Dispose() }
        $split = $text.IndexOf("`r`n`r`n")
        if ($split -lt 0) { throw 'Missing HTTP header terminator' }
        $headers = $text.Substring(0, $split)
        $body = $text.Substring($split + 4)
        $status = [int]($headers.Split("`r`n")[0].Split(' ')[1])
        if ($headers -notmatch '(?im)^Content-Length: (\d+)\r?$') { throw 'Missing response length' }
        if ([int]$Matches[1] -ne [Text.Encoding]::UTF8.GetByteCount($body)) { throw 'Wrong response length' }
        [pscustomobject]@{ Status=$status; Headers=$headers; Body=$body; Json=($body | ConvertFrom-Json) }
    } finally { $client.Close() }
}
function Request([string]$method, [string]$path, [string]$body = '', [string]$extra = '') {
    $length = [Text.Encoding]::UTF8.GetByteCount($body)
    RawRequest "$method $path HTTP/1.1`r`nHost: 127.0.0.1:8080`r`nContent-Type: application/json`r`nContent-Length: $length`r`n${extra}Connection: close`r`n`r`n$body"
}
try {
    $env:PATH = 'C:/msys64/ucrt64/bin;' + $env:PATH
    $probe = New-Object System.Net.Sockets.TcpClient
    $occupied = $false
    try { $probe.Connect('127.0.0.1',8080); $occupied = $true } catch {} finally { $probe.Close() }
    if ($occupied) { throw 'Port 8080 is occupied; stop that server before this isolated test.' }
    $server = Start-Process -FilePath "$projectRoot/build/trafficmind.exe" -ArgumentList '--server' -WorkingDirectory $projectRoot -WindowStyle Hidden -PassThru -RedirectStandardOutput "$projectRoot/build/http_server.log" -RedirectStandardError "$projectRoot/build/http_server_error.log"
    $ready = $false
    for ($attempt = 0; $attempt -lt 30; $attempt++) {
        if ($server.HasExited) { throw 'Server exited before becoming ready.' }
        try { $health = Request GET /api/health; $ready = $health.Status -eq 200; if ($ready) { break } } catch { $lastHealthError = $_ }
        Start-Sleep -Milliseconds 100
    }
    if (-not $ready) { throw "Server health failed: $lastHealthError" }
    Check $ready 'real server health'
    $initial = Request GET /api/state
    Check ($initial.Json.simulation.currentTick -eq 0 -and $initial.Json.roads.Count -eq 10 -and $initial.Json.intersections.Count -eq 4 -and $initial.Json.vehicles.Count -eq 0) 'initial coherent JSON snapshot'
    foreach ($path in @('/api/analytics','/api/intersections','/api/vehicles')) { Check ((Request GET $path).Status -eq 200) "read $path" }
    Check ((Request POST /api/vehicles '{"type":"NORMAL","source":0,"destination":3}').Status -eq 201) 'HTTP vehicle creation'
    Check ((Request POST /api/emergency '{"type":"AMBULANCE","source":1,"destination":3}').Status -eq 201) 'HTTP emergency creation'
    $state = (Request GET /api/state).Json
    Check ($state.statistics.totalGenerated -eq 2 -and $state.emergency.pendingCount -eq 1) 'creation updates real engine'
    Check ((Request POST /api/vehicles '{').Status -eq 400) 'malformed JSON rejected'
    Check ((Request POST /api/vehicles '{"type":"NORMAL","source":-1,"destination":3}').Status -eq 400) 'invalid intersection rejected'
    Check ((Request POST /api/simulation/pause).Status -eq 409) 'invalid lifecycle conflict'
    Check ((Request POST /api/simulation/start '{}').Status -eq 200) 'start over HTTP'
    $before = (Request GET /api/state).Body
    Check ((Request GET /api/state).Body -eq $before) 'GET never advances RUNNING state'
    $tick = Request POST /api/simulation/tick
    Check ($tick.Json.simulation.currentTick -eq 1 -and $tick.Json.statistics.simulationTick -eq 1) 'running tick returns coherent snapshot'
    Check ((Request POST /api/simulation/pause).Status -eq 200 -and (Request POST /api/simulation/tick).Status -eq 409) 'pause blocks client tick'
    Check ((Request POST /api/simulation/step).Json.simulation.currentTick -eq 2) 'manual paused step'
    Check ((Request POST /api/simulation/resume).Status -eq 200) 'resume over HTTP'
    $consistent = $true
    for ($i = 0; $i -lt 60; $i++) {
        $snapshot = (Request POST /api/simulation/tick).Json
        $stats = $snapshot.statistics
        if ($stats.totalGenerated -ne ($stats.waitingVehicles + $stats.travellingVehicles + $stats.blockedVehicles + $stats.completedVehicles) -or $stats.simulationTick -ne $snapshot.simulation.currentTick) { $consistent = $false }
        $queued = 0
        foreach ($intersection in $snapshot.intersections) {
            foreach ($lane in $intersection.lanes) {
                $queued += $lane.queueLength
                if ($lane.vehicleIds.Count -ne $lane.queueLength -or $lane.orderedVehicleIds.Count -ne $lane.queueLength) { $consistent = $false }
                if ($lane.queueLength -gt 0 -and $lane.orderedVehicleIds[0] -ne $lane.frontVehicleId) { $consistent = $false }
            }
        }
        if ($queued -ne $stats.waitingVehicles) { $consistent = $false }
    }
    Check ($consistent -and $snapshot.statistics.completedVehicles -eq 2 -and $snapshot.statistics.emergencyVehiclesHandled -eq 1) '60 HTTP ticks conserve vehicles and complete emergency'
    Check ((Request POST /api/simulation/stop).Status -eq 200) 'stop over HTTP'
    Check ((Request POST /api/simulation/reset).Body -eq $initial.Body) 'reset restores initial snapshot'
    Check ((Request GET /missing).Status -eq 404 -and (Request DELETE /api/vehicles).Status -eq 405) 'unknown route and wrong method'
    $cors = Request OPTIONS /api/vehicles '' "Origin: http://127.0.0.1:5500`r`nAccess-Control-Request-Method: POST`r`nAccess-Control-Request-Headers: content-type`r`n"
    Check ($cors.Status -eq 200 -and $cors.Headers.Contains('Access-Control-Allow-Origin: http://127.0.0.1:5500')) 'narrow CORS preflight'
    Check ((Request POST /api/simulation/step '' "Origin: https://example.org`r`n").Status -eq 403) 'foreign origin rejected before mutation'
    Check ((Request POST /api/simulation/step '' "Origin: null`r`n").Status -eq 403) 'file origin rejected'
    Check ((RawRequest "GET /api/health HTTP/1.1`r`nHost: attacker.test:8080`r`n`r`n").Status -eq 400) 'invalid host rejected'
    Check ((RawRequest "POST /api/simulation/step HTTP/1.1`r`nHost: 127.0.0.1:8080`r`nContent-Length: 0`r`nContent-Length: 0`r`nContent-Type: application/json`r`n`r`n").Status -eq 400) 'duplicate framing rejected'
    Check ((RawRequest "POST /api/simulation/step HTTP/1.1`r`nHost: 127.0.0.1:8080`r`nTransfer-Encoding: chunked`r`n`r`n").Status -eq 400) 'unsupported chunked framing rejected'
    Check ((RawRequest "POST /api/vehicles HTTP/1.1`r`nHost: 127.0.0.1:8080`r`nContent-Length: 4097`r`nContent-Type: application/json`r`n`r`n").Status -eq 413) 'oversized request rejected before reading body'
    Check ((RawRequest "POST /api/simulation/step HTTP/1.1`r`nHost: 127.0.0.1:8080`r`nContent-Type: application/json`r`n`r`n").Status -eq 411) 'missing content length rejected'
    Check ((RawRequest "POST /api/simulation/step HTTP/1.1`r`nHost: 127.0.0.1:8080`r`nContent-Length: 0`r`nContent-Type: text/plain`r`n`r`n").Status -eq 415) 'incorrect content type rejected'
    $largeHeader = 'x' * 8200
    Check ((RawRequest "GET /api/health HTTP/1.1`r`nHost: 127.0.0.1:8080`r`nX-Large: $largeHeader`r`n`r`n").Status -eq 431) 'header limit enforced'
    Check ((RawRequest "POST /api/simulation/step HTTP/1.1`r`nHost: 127.0.0.1:8080`r`nContent-Type: application/json`r`nContent-Length: 2`r`n`r`n{").Status -eq 408) 'incomplete body times out without mutation'
    Check ((Request GET /api/state).Body -eq $initial.Body) 'all transport rejections leave state unchanged'
    foreach ($case in @(
        @{ Method='POST'; Path='/api/health'; Allow='GET, OPTIONS' },
        @{ Method='GET'; Path='/api/simulation/step'; Allow='POST, OPTIONS' },
        @{ Method='DELETE'; Path='/api/vehicles'; Allow='GET, POST, OPTIONS' }
    )) {
        $response = Request $case.Method $case.Path
        Check ($response.Status -eq 405 -and $response.Headers -match ('(?m)^Allow: ' + [regex]::Escape($case.Allow) + '\r?$')) "route-specific Allow for $($case.Path)"
    }
    $originHeader = "Origin: http://127.0.0.1:5500`r`n"
    foreach ($case in @(
        @{ Status=400; Headers="Content-Length: 0`r`nContent-Length: 0`r`nContent-Type: application/json`r`n" },
        @{ Status=411; Headers="Content-Type: application/json`r`n" },
        @{ Status=413; Headers="Content-Length: 4097`r`nContent-Type: application/json`r`n" },
        @{ Status=415; Headers="Content-Length: 0`r`nContent-Type: text/plain`r`n" }
    )) {
        # Origin AFTER the failing framing header must still be validated.
        $response = RawRequest "POST /api/vehicles HTTP/1.1`r`nHost: 127.0.0.1:8080`r`n$($case.Headers)$originHeader`r`n"
        Check ($response.Status -eq $case.Status -and $response.Headers.Contains('Access-Control-Allow-Origin: http://127.0.0.1:5500')) "allowed-origin CORS on transport $($case.Status)"
    }
    foreach ($origins in @(
        "Origin: https://example.org`r`n",
        "Origin: http://127.0.0.1:5500`r`nOrigin: https://example.org`r`n",
        "Origin: http://127.0.0.1:5500`r`nOrigin: http://127.0.0.1:5500`r`n",
        "Origin: http://127.0.0.1:5500`r`nOrigin : https://example.org`r`n"
    )) {
        $response = RawRequest "POST /api/vehicles HTTP/1.1`r`nHost: 127.0.0.1:8080`r`nContent-Length: 4097`r`n$origins`r`n"
        Check (-not $response.Headers.Contains('Access-Control-Allow-Origin:')) 'error never reflects foreign, duplicate or malformed origin'
    }
    $response = RawRequest "POST /api/vehicles HTTP/1.1`r`nHost: 127.0.0.1:8080`r`nContent-Type: application/json`r`nContent-Length: 2`r`n$originHeader`r`n{"
    Check ($response.Status -eq 408 -and $response.Headers.Contains('Access-Control-Allow-Origin: http://127.0.0.1:5500')) 'CORS preserved on body timeout with complete valid headers'
    Check ((Request GET /api/state).Body -eq $initial.Body) 'new transport regressions do not mutate state'
    for ($i = 0; $i -lt 128; $i++) {
        $created = Request POST /api/vehicles '{"type":"NORMAL","source":0,"destination":0}'
        if ($created.Status -ne 201 -or $created.Json.vehicleId -ne $i + 1) { throw 'ID sequence failure' }
    }
    Check ((Request POST /api/vehicles '{"type":"NORMAL","source":0,"destination":0}').Status -eq 409) 'engine vehicle limit through HTTP'
    Check ((Request GET /api/state).Json.statistics.completedVehicles -eq 128) 'zero-road trips are completed and retained'
    if (Test-Path build/serializer_snapshots.json) {
        $fixtures = Get-Content build/serializer_snapshots.json -Raw | ConvertFrom-Json
        Check ($fixtures.Count -eq 4 -and $fixtures[2].vehicles[0].roadProgress -gt 0.33 -and $fixtures[3].vehicles[0].status -eq 'COMPLETED') 'independent JSON parser validates serializer fixtures'
    }
    Write-Output "HTTP suite: $script:checks passed, 0 failed"
} finally {
    if ($null -ne $server) { if (-not $server.HasExited) { Stop-Process -Id $server.Id }; $server.Dispose() }
    Pop-Location
}
