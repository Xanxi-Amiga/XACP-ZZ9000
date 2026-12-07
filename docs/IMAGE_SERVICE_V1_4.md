# XACP Image Service ABI 1.4

Opcode: `0x0220`.

Version 1.4 keeps the v1.3 command layout and v1.8 1 MiB transport window, but
adds cooperative JPEG scheduling.  `DECODE` may remain `BUSY` across many
firmware idle polls; clients must wait for `DONE` or `ERROR` and may issue
`CANCEL` if they abort.

Public sequence:

`QUERY -> BEGIN -> FEED* -> DECODE -> GET_TILE* -> CLOSE`

JPEG output is sequential.  `GET_TILE(y, rows)` requires `y` to equal the next
output row.  Firmware clamps each successful tile to at most 16 rows, regardless
of a larger request.  This is intentional to bound Core0 service latency.

Limits:

- 32 MiB compressed input
- 8192 max width / height
- 24 MiPixels JPEG/source ceiling
- 72 MiB decoder allocation budget
- 1 MiPixel PNG safety ceiling in 1.4
- 128 KiPixel DIRECT_P96 diagnostic ceiling

Capability bit `XACP_IMAGE_CAP_COOPERATIVE_DECODE` identifies this scheduling
model.
