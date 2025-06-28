# couderline

A toolkit for making a telescope mirror and the telescope around it. It plans the grinding,
draws the Couder screen to test through, reduces Foucault readings to a figure and says what to
do next, and lays out the tube, the diagonal, the cell and the eyepieces of a Newtonian, or the
secondary of a Cassegrain.

```
$ couderline reduce examples/garden-six/mirror.ini examples/garden-six/readings.csv
2025-04-20
zone  middle  measured  ideal   error  tolerance  spread
   1    15.6     0.000  0.000   0.000      0.842   0.004
   2    37.6     0.234  0.240  -0.005      0.349   0.009
   3    48.9     0.439  0.441  -0.002      0.267   0.015
   4    58.0     0.638  0.641  -0.004      0.225   0.007
   5    65.9     0.829  0.841  -0.012      0.199   0.005
   6    72.9     1.033  1.040  -0.007      0.180   0.004
conic -0.99; wavefront under 1/100 wave peak to valley, under 1/100 rms, Strehl 1.00 at 550 nm
Rayleigh's quarter wave met, Marechal's fourteenth met
within every tolerance: it is finished, and ready to be coated
```

## Building

couderline is C++20 with no dependencies outside the standard library; the tests use Catch2,
which CMake fetches.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build
./build/couderline help
```

## A mirror file

A mirror is described in an ini file. Lengths take their unit: `6 in`, `152.4 mm`, `1.2 m`.

```ini
[mirror]
name = Garden six
diameter = 6 in
focal ratio = 8          ; or: focal = 48 in
conic = -1               ; a paraboloid; 0 is a sphere
thickness = 1 in
glass = pyrex            ; plate, pyrex, borofloat, bk7, quartz, zerodur
telescope = newtonian    ; or cassegrain, for a primary with a secondary

[screen]
zones = 6                ; zones of equal area, or: edges = 0, 31, 44, 54, 62, 69, 76.2
hole = 15 mm             ; a centre hole in the screen
read at = middle         ; or area, the radius that halves each zone

[tester]
source = moving          ; the source rides with the knife, or fixed
wavelength = 550 nm

[tube]
focuser = 2.4 in
in travel = 15 mm
field = 12 mm            ; the field to light fully
diagonal = 38 mm

[balance]
cell = 0.8 kg
tube = 2.5 kg
finder = 0.3 kg at 1150 mm
heavier eyepiece = 0.5 kg
```

Only `[mirror]` is needed. Any command about a mirror also takes its figures as options:
`couderline mirror --diameter 6in --focal-ratio 8`.
Lengths are shown in millimetres; give any command `--inches` to have them in inches.

## Readings

Foucault readings go in a CSV sheet, a column for each night. A zone may be read more than once;
the readings are averaged and their scatter reported. A heading may give its unit in brackets.

```
zone,2025-04-12,2025-04-20 (mm)
1,0.31,0.30
1,0.30,0.31
2,0.52,0.54
3,0.70,0.75
4,0.88,0.95
5,1.07,1.14
6,1.27,1.34
```

`couderline worksheet mirror.ini` prints a sheet to take to the tester; with `--csv` it prints
this sheet with the readings left blank.

## Commands

| command | what it does |
|---|---|
| `mirror` | the geometry, the blank, and what figuring must take off |
| `sag` | the depth of the surface across the mirror, and its departure from the spheres |
| `grind` | the schedule of grits from where the curve stands, by a spherometer reading if given |
| `lap` | the pitch lap: its facets, its pitch and a pattern to cut it by |
| `spherometer` | a reading as a radius of curvature, or the reading a curve should give |
| `measure` | a radius of curvature from a tape, a source and its image, or the sun |
| `zones` | the screen's zones, the reading a perfect mirror gives each, and its tolerance |
| `mask` | a Couder screen drawn to print at its size and cut out |
| `worksheet` | a night's test sheet, or a blank readings sheet |
| `reduce` | a night's readings reduced to the conic, the wavefront and what to do next |
| `profile` | the surface the readings describe, and the zones to work |
| `ronchi` | the ronchigram a grating shows, to compare with the glass |
| `astigmatism` | astigmatism from the null on two diameters, and whose it is |
| `startest` | how to star test the mirror, and what its figure shows there |
| `tolerance` | how close to its figure the mirror must be |
| `tube` | a Newtonian's tube laid out round the mirror and focuser |
| `diagonal` | the diagonal that lights a field fully |
| `spider` | what the diagonal's vanes block, and the spikes they throw |
| `cell` | the cell a mirror wants and where its points go |
| `balance` | where a Dobsonian's tube balances, and the bearings that hold it |
| `rocker` | how a Dobsonian's two motions feel, and where its azimuth pads go |
| `cool` | how long the mirror takes to settle to the night air |
| `dew` | the night's dew point, and the heat that keeps the optics clear |
| `eyepiece` | what an eyepiece shows, or a set to start with |
| `sky` | resolution, reach, and what the obstruction and coatings cost |
| `mtf` | the contrast the telescope passes at each scale of detail |
| `field` | the coma free field, collimation tolerance and depth of focus |
| `cassegrain` | a two mirror telescope laid out from its primary |
| `check` | what a mirror maker would query in a design |
| `compare` | two to four mirror designs side by side |
| `library` | every mirror file in a folder, and what a check of each finds |
| `glasses` | the glasses a blank may be, and what matters of each |
| `convert` | a quantity from one unit into another |
| `design` | the whole telescope in one Markdown report |

`couderline COMMAND --help` gives a command's options. Commands exit 0 when all is well, 1 when
the input cannot be used, 2 when they were called wrongly, and 3 when there is something to
report: a mirror not yet within its tolerance, a design worth querying.

## Choosing a mirror

Before buying a blank, `compare` sets designs side by side. A slow six inch is the gentle first
mirror; a fast ten inch shows more, and asks more of the maker at every step.

```
$ couderline compare examples/garden-six/mirror.ini examples/ten-inch-f4.ini
                        Garden six  Ten inch f/4
diameter                152.4 mm    254.0 mm
focal ratio             8.0         4.0
a sphere is off, waves  0.26        3.52
conic held to           +/- 0.95    +/- 0.07
diameters agree to      0.14 mm     0.04 mm
grinding wets           160         761
blank, kg               1.01        4.37
cooling 10 C, minutes   133         214
tube length             1291.4 mm   1149.6 mm
obstruction, %          25          28
faintest stars          13.5        14.6
coma free field         7.3 mm      0.9 mm
collimate to            3.7 mm      0.5 mm
```

## How the figures are worked out

- **Foucault readings.** A source moving with the knife nulls a zone at the zone's own centre of
  curvature, h²/2R beyond the centre's on a paraboloid; a fixed source reads twice that. Each
  zone's error of focus is a slope of the surface, -δh/R²; the slopes are summed out from the
  centre, and the best refocus, a term in h² fitted over the zones' areas, is taken off. The
  wavefront is twice the surface, and the Strehl ratio is Maréchal's exp(-(2πσ)²). The conic is
  fitted to the readings with its standard error, and advice is held back when three of those
  span the whole tolerance.
- **Tolerances.** Rayleigh's quarter wave peak to valley and Maréchal's fourteenth rms. A conic
  `ΔK` from the one wanted gives ΔK·D/(2048F³) at best focus. Each zone is held to the reading
  error that keeps its light inside the Airy disc at the focus, a criterion in the spirit of
  Millies-Lacroix's.
- **Grinding.** The wet sets each grit takes are a rule of thumb from mirror makers' logs:
  removal goes with the square root of the grain size and falls with the mirror's area. Each grit
  after the first takes off three times the pits of the one before.
- **The cell.** The sag on an edge ring is plate theory; the number of points, and where they go,
  are the usual rules and typical results of cell optimisation, to start from rather than to
  trust for a thin mirror.
- **Cassegrains.** The spacing comes from the secondary imaging the primary's focus to the final
  focus; the conics from the third order condition for no spherical aberration on the axis.
- **Cooling.** The mirror is taken as one body losing heat from its whole surface to the air,
  still or with a fan; conduction through the glass is quicker than that and is left out.
- **Astigmatism.** Two diameters with radii a distance dR apart put D²·dR/4R² of astigmatism on
  the wavefront, peak to valley. Turned a quarter turn, the mirror's own astigmatism changes sign
  and the stand's does not, so two readings split the one from the other.
- **The star test.** A focus shift d puts d/8F² of defocus on the wavefront; a mirror short of
  its conic focuses its edge nearer, so its outer ring is the bright one inside focus.
- **Contrast.** The MTF is the overlap of the pupil, an annulus with the diagonal's hole, with
  itself shifted; a wavefront error takes off what Shannon's rule says, most at half the cutoff.
- **Dew.** Magnus's formula with Sonntag's constants, over water, and over ice for a frost point.
  A strip heater is taken to put a tenth of its heat into the glass.
- **The lap and the rocker.** The lap's grid is set off a quarter of a facet from the centre;
  a cut facet less than a quarter inside the edge is pared away. A Dobsonian's pads are matched
  for the same push at the eyepiece up and round at 45 degrees.

## Layout

```
include/couderline/   the library's headers
src/                  the calculations
src/cli/              the commands
tests/                a test file for each part, the command line, and every example
examples/             mirror files, three nights of readings on a six inch and two on a ten inch
```
