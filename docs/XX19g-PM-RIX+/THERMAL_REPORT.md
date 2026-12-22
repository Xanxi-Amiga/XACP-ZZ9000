# XX19g-PM-RIX+ — Thermal evaluation

## Summary

Development measurements showed approximately **4°C reduction of the Zynq-to-interior temperature differential** from RasterIX clock gating alone and approximately **9°C reduction** from combining gating with the lowest ARM frequency. These are rounded results from one Amiga system, not guaranteed changes in absolute temperature, electrical power or maximum safe operating limits.

The mechanisms are independent: the ARM frequency divider reduces CPU activity-related heat when a lower profile is selected, and automatic clock gating removes clock-driven switching in the idle RasterIX block. Full performance remains available in automatic modes. No voltage changes, undervolting or overclocking are involved.

## Method

6 December 2026. Amiga 4000, 68060 at 50 MHz, ZZ9000 with industrial Zynq module, densely populated case with very limited airflow. No active 3D rendering. Sensei recorded the Zynq internal sensor and a second sensor inside the Amiga near its centre. The case warmed over the course of the session, so we compare the **temperature difference** rather than subtracting absolute Zynq measurements taken at different case temperatures.

`Delta T = Zynq temperature - temperature at the centre of the Amiga`

## Historical comparison

| ARM frequency | RasterIX running, ΔT (°C) | RasterIX parked, ΔT (°C) |
| ---: | ---: | ---: |
| 666 MHz | 24.00 | 20.35 |
| 111 MHz | 18.40 | 15.20 |

![Temperature difference by ARM frequency and RasterIX clock state](images/thermal_comparison.png)

At 666 MHz, gating reduces the historical differential by 3.65°C (approximately 4°C). With RIX running, lowering the ARM frequency to 111 MHz reduces it by 5.60°C. Combining both changes reduces the differential by 8.80°C (approximately 9°C) relative to the 666 MHz/RIX running baseline.

### Recorded individual measurements

| ARM MHz | RIX | Zynq °C | Amiga centre °C | ΔT °C |
| ---: | --- | ---: | ---: | ---: |
| 666 | ON | 67.4 | 43.7 | 23.7 |
| 666 | OFF | 64.9 | 44.7 | 20.2 |
| 111 | OFF | 61.8 | 45.9 | 15.9 |
| 111 | OFF | 61.4 | 45.7 | 15.7 |
| 111 | ON | 64.7 | 46.0 | 18.7 |
| 111 | ON | 64.6 | 46.2 | 18.4 |

The surviving individual observations support the amplitude of the historical comparison, but do not reproduce every summary value exactly. The complete original sampling series and aggregation method are not established. The comparison above is therefore reported as a historical development summary, not as a statistically averaged result or a controlled equilibrium measurement.

## Interpretation and limitations

Measurements are from the development implementation before the final governor, using comparable endpoint ARM frequencies and RasterIX clock states. The results characterise the two mechanisms, not the average temperature of the final ECO+ profile under a changing workload. No intermediate-frequency temperatures have been extrapolated. Actual cooling depends on case airflow, ambient conditions, hardware, workload and time spent in the low-power states. Maintain adequate ventilation during prolonged rendering; this is not a thermal-throttling controller.

An independent tester (Fitzsteve) estimated roughly 3°C lower temperatures with RasterIX parking in his system during mixed usage. This is an indicative external observation, not an instrumented matched steady-state experiment.

See [RTG performance](RTG_PERFORMANCE.md) and [ZZPowerManager](ZZPowerManager.md) for profile selection.
