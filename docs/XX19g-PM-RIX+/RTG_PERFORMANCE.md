# XX19g-PM-RIX+ — RTG performance at fixed ARM frequencies

## Method

P96Speed 1.2, 17 December 2026. Amiga 4000/AGA, 68060 at 50 MHz, ZZ9000, Picasso96, 1024 × 768 32-bit BGRA, Chip/Fast approximately 2/400 MB, OS/WB V40.68/V40.42, SetPatch V44.17. Measurements at five fixed ARM frequencies on a PM development build preceding the final governor. Reported operations per second; one recorded run per setting. The exact RasterIX policy during this benchmark and statistical repeatability are not documented. These measurements do not measure automatic-profile response time.

![Relative RTG performance at fixed frequencies](images/rtg_performance.png)

Several primitives and Intuition operations are nearly unchanged, whereas rectangle fills, scrolling and bitmap transfers lose throughput as ARM frequency decreases. Text and line drawing show intermediate sensitivity. Workbench remained comfortable in light everyday use even at low frequencies on the tested machine. No composite score is claimed; the benchmark does not imply identical RTG speed for all profiles. Ordinary RTG activity already classified as background does not necessarily request a boost. Choose an automatic profile such as BALANCED for more RTG-intensive work, ECO+ for general XACP usage, or a low fixed frequency for native Amiga workloads when its trade-offs are acceptable.

## Complete results (operations per second)

| Test | 666 MHz | 333 MHz | 222 MHz | 166 MHz | 111 MHz |
| --- | ---: | ---: | ---: | ---: | ---: |
| RectFill() | 3370 | 1971 | 1354 | 1002 | 634 |
| RectFill() Pattern | 1919 | 1112 | 759 | 569 | 365 |
| WritePixel() | 141031 | 141632 | 141082 | 141052 | 141036 |
| WriteChunkyPixels() | 200 | 200 | 200 | 200 | 200 |
| WritePixelArray8() | 199 | 199 | 199 | 199 | 199 |
| WritePixelLine8() | 12266 | 12265 | 12249 | 12263 | 12246 |
| DrawEllipse() | 7124 | 7086 | 7094 | 7102 | 7095 |
| DrawCircle() | 8307 | 8238 | 8242 | 8265 | 8237 |
| Draw() | 23361 | 18885 | 15853 | 13525 | 10308 |
| Draw() Hor/Ver | 21087 | 18834 | 16811 | 14973 | 12130 |
| ScrollRaster() X | 66 | 34 | 23 | 17 | 11 |
| ScrollRaster() Y | 164 | 119 | 84 | 66 | 44 |
| Text() | 8332 | 7559 | 6831 | 6213 | 5136 |
| BltBitMap() | 8238 | 6462 | 5158 | 4252 | 3059 |
| BltBitMapRastPort() | 6848 | 5537 | 4526 | 3798 | 2787 |
| BitMapScaling() | 77 | 76 | 75 | 74 | 72 |
| OpenWindow() | 81 | 93 | 90 | 87 | 82 |
| MoveWindow() | 295 | 372 | 306 | 315 | 268 |
| SizeWindow() | 111 | 107 | 113 | 116 | 100 |
| CON-Output | 330 | 250 | 187 | 163 | 120 |
| ScreenToFront() | 58 | 58 | 58 | 59 | 58 |

The data are also available as [CSV](P96Speed.csv). Original captures: [666 MHz](images/p96speed/666MHz.webp), [333 MHz](images/p96speed/333MHz.webp), [222 MHz](images/p96speed/222MHz.webp), [166 MHz](images/p96speed/166MHz.webp), [111 MHz](images/p96speed/111MHz.webp).

See [Thermal evaluation](THERMAL_REPORT.md) and [ZZPowerManager](ZZPowerManager.md).
