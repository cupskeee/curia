# Pictures of the chat window

Made for Curia; no game assets and nothing from another project. Embedded in the executable by
`cmake/EmbedFile.cmake` (`app/CMakeLists.txt`), so nothing is read from disk at run time.

| File | Size | Use |
|---|---|---|
| `advisor.png` | 144x144 | the advisor's portrait beside an answer (drawn as a circle, 45 px at scale 1) |
| `crest.png` | 512x88, transparent | the crown over the title (210 px wide at scale 1) |

The macOS app icon is `app/resources/macos/Curia.icns`: a medieval letter C with a crown.
The sizes are about twice what is drawn, so the pictures stay sharp on a high-density display.
