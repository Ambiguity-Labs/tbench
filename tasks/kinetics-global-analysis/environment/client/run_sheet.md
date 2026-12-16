# Stopped-flow run sheet — step 4 hydrolysis, intermediate characterisation

Chemistry: the step-4 ester A hydrolyses under the process conditions (pH 10.2 borate,
large excess of base, so both steps are pseudo-first-order) to the final product C through
a yellow intermediate B:  A -> B -> C.  No other species absorb in the window.

Instrument: stopped-flow with diode-array detection, 1.00 cm observation cell,
250–600 nm at 2 nm. Logarithmic time base. Time stamps are seconds after the flow stopped
(trigger). Mixing dead time of this unit: 1.3 ms (calibrated last month).

Concentrations: [A]0 = 80.0 µM after mixing (1:1 mix), identical for all four runs.

Runs (one shot each, thermostatted cell):
- `sf_15C.csv`, `sf_25C.csv`, `sf_35C.csv`, `sf_45C.csv`
  First row: `time_s` followed by the wavelengths (nm). Each further row: time, then
  absorbance at each wavelength.

Supporting data: the intermediate B was isolated last year as its sodium salt at −20 °C
and characterised separately. Its molar absorptivity at its visible maximum is
ε(468 nm) = 24 500 ± 400 M⁻¹ cm⁻¹ in the same buffer.
