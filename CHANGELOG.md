# Changes

## 0.2.0, 2025-06-28

From the bench to the sky: the steps either side of the Foucault test.

- `sag`: the depth of the surface across the mirror, and its departure from the sphere of the
  centre's curvature and from the best sphere, the one figuring starts from.
- `measure`: the radius of curvature from a tape to the null, a source and its image, or the
  sun's image, and how far that is from the design.
- `lap`: a pitch lap's facets set off from the centre, the pitch it takes and the grade for the
  room, and a pattern of it to cut the channels by.
- `astigmatism`: the astigmatism from the null on two diameters, and, with the mirror turned a
  quarter turn, how much is the mirror's and how much the stand's.
- `startest`: how far to rack either side of focus, and how a conic error shows there.
- `mtf`: the contrast passed at each scale of detail, with the diagonal and the figure.
- `dew`: the dew point, or the frost point, and the heat that keeps each optic clear.
- `rocker`: how a Dobsonian's two motions feel, and where the azimuth pads go to match them.
- `library`: every mirror file in a folder, and what a check of each finds.
- `compare`: two to four designs side by side, from how hard each is to figure to what it
  shows on the sky.
- `spider`: the light the diagonal's vanes block and the spikes they throw.
- `grind` says how much grit to have for each stage and how much glass the mirror loses.
- `profile --csv` writes the surface for a spreadsheet or a plotting program.
- Any command given `--inches` shows its lengths in inches.
- The design report has a polishing section, the best sphere, the astigmatism tolerance, the
  star test and what the diagonal costs in contrast. The worksheet has a table for the
  astigmatism readings and a line for the star test.
- `check`, `tube`, `sky`, `measure`, `dew`, `lap` and `startest` take `--json`.

Fixed

- A whole number option given past what an int holds, `--zones 1e20`, was converted before its
  range was looked at. It is now refused as a usage error, as is any whole number out of range.
- JSON wrote counts as `19.0`; a count is now written as `19`.
- The design report began its cell sentence in lower case.

## 0.1.0, 2025-05-16

The first release: the mirror's geometry and blank, the grinding schedule, the spherometer, the
Couder screen and its mask, the Foucault worksheet, the reduction of a night's readings or of
every night, the surface profile, the Ronchi test, tolerances, the Newtonian's tube, diagonal,
cell, cooling, eyepieces and sky, Cassegrain layouts, a Dobsonian's balance, the design check and
report, and conversions between units.
