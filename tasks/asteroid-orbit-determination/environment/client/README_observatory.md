# K26V07X — follow-up astrometry from station X74

Object: near-Earth asteroid candidate K26V07X (packed provisional designation),
discovered at X74 on 2026-10-20 and followed on ten nights until 2026-11-24.

Files
- `K26V07X_astrometry.txt` — all our measurements, MPC 80-column format, one per line,
  in time order. Times are UTC (mid-exposure). RA/Dec are J2000 astrometric positions
  reduced against Gaia DR3.
- `ObsCodes_excerpt.txt` — our station's entry in MPC observatory-code format
  (east longitude in degrees, parallax constants rho*cos(phi'), rho*sin(phi') in units of
  the Earth's equatorial radius, 6378.137 km).
- `earth_geocentre_ephemeris.csv` — heliocentric position of the Earth's centre,
  J2000 equatorial axes, AU, tabulated every 0.25 d in TDB (from our ephemeris service).

Time scales: TT − UTC = 69.184 s throughout this period; take TDB = TT.
Per-measurement astrometric uncertainty from the reduction pipeline: about 0.25″ in each
coordinate.
