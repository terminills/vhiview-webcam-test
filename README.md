# Webcam test kit for AROS x86_64

**Download:** `webcam-test-x86_64-1.1.lha` from the [latest release](../../releases/latest) (VHITV, vhiview, VHIProbe and this README). Unpack it with LHA.

Three small programs that check a USB (UVC) webcam with AROS master's uvc.class. Run them from a Shell, in the
drawer you unpacked them to. No driver name is needed: each program uses the first camera uvc.class has bound
(uvc0.vhi, uvc1.vhi, ... then the older uvc.library) and prints which one it found and the camera's USB details.

1. VHITV  - the live picture in a window
     VHITV
   N/P switch input, Q quits. VHITV uvc1.vhi picks a second camera.

2. vhiview - frame rate and CPU time
     vhiview LIST                 the camera's modes (sizes and frame rates)
     vhiview NOWINDOW FRAMES=300  capture without a window; prints frames per second and CPU use
     vhiview                      live picture until the window is closed or Ctrl-C
     vhiview LIB=uvc1.vhi         a second camera

3. VHIProbe - one-frame check
     VHIProbe
   Opens the camera, grabs one frame and ends with PASS or FAIL.
     VHIProbe uvc0.vhi RAM:frame.raw   also saves the frame (raw RGB) to RAM:frame.raw

When something fails, the programs print the reason and then two logs: what uvc.class recorded about the camera
(binding, stream setup, transfer errors, rejected frames, frame counts) and the USB stack's warnings and errors.
VHITV prints this once after three failed captures in a row. Please send back everything the programs print.

If no camera driver is found, uvc.class has not bound the camera: check in Trident that the camera is listed and
bound to uvc.class, then unplug and replug it.

Tested 2026-12-20 under QEMU with AROS master (2026-11-30 build) and a USB 3 UVC capture device passed through:
all three programs found the camera without a driver name, vhiview captured 30 fps, VHIProbe passed and VHITV
showed the live picture.

Source
------
VHITV.c      the live-view client
vhiview.c    based on AROS master developer/debug/test/camera/vhiview.c
VHIProbe.c   the one-frame VHI check
vhikit.h     shared: camera driver discovery, VHI error names, USB details, uvc.class and Poseidon logs
LICENSE      the AROS Public License (all files: copyright The AROS Development Team)

Built with the x86_64-aros GCC 15.2 cross compiler against an SDK whose vhi.h and devices/uvc_capture.h are
identical to AROS master:
    x86_64-aros-gcc -O2 -Wall -o VHITV VHITV.c   (likewise vhiview.c and VHIProbe.c)
