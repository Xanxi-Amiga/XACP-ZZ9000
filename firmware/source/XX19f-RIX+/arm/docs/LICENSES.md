# Licensing notes

This source distribution contains code from multiple upstream components.

- The ZZ9000 firmware tree is derived from the MNT ZZ9000 firmware and keeps
  its GPL-3.0-or-later notices where present. New firmware integration code in
  `zz_image.c` and `zz_image_jpeg_stream.inc` is marked GPL-3.0-or-later for
  compatibility with that tree.
- The JPEG row-output adapter is compiled after the pinned
  `stb_image.h` implementation and uses stb_image private JPEG structures and
  routines. `stb_image.h` retains its upstream public-domain/MIT terms in the
  file itself.
- The small XACP public ABI headers and 68k client under `sdk/` are marked
  0BSD by Xanxi.
- Xilinx/AMD BSP files retain their upstream notices.

Keep all upstream notices and license texts intact. See the firmware source
license summary and repository firmware COPYING file.
