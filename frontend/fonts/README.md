# Bundled fonts

The local WOFF2 files are the regular (400), Latin subsets of Bungee and Space Mono.
Both use the SIL Open Font License 1.1; the complete license and copyright notices
are in Bungee-OFL.txt and SpaceMono-OFL.txt. These files ship with the frontend;
the page never requests fonts from the internet.

Original binary sources, retrieved during development:

- Bungee: https://fonts.gstatic.com/s/bungee/v17/N0bU2SZBIuF2PU_0DXR1.woff2
- Space Mono: https://fonts.gstatic.com/s/spacemono/v17/i7dPIFZifjKcF5UAWdDRYEF8RQ.woff2
- License sources: https://github.com/google/fonts/tree/main/ofl/bungee and
  https://github.com/google/fonts/tree/main/ofl/spacemono

The HTML and CSS use relative local paths, with Impact / Arial Black and monospace
fallbacks. Additional characters outside these subsets use the fallback fonts.
