# Nonnegativity obligations — flight-control verification job FCV-118

`obligations.json` lists the polynomial inequalities p(x) >= 0 (for all real x) that our
stability and barrier arguments depend on. Each entry has an `id`, the variable names, the
polynomial as exact rational coefficients over exponent vectors (`terms`: `[coefficient,
[e1, ..., en]]`, meaning coefficient * x1^e1 * ... * xn^en), a readable `expression`, and a
short note on where it came from.

The proof-assistant side of the pipeline only accepts exact rational objects; floating
point numbers are rejected.
