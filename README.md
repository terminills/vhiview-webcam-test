# Webcam test kit for AROS x86_64

**Download:** the `webcam-test-x86_64.lha` file attached to the [v1.0 release](../../releases/tag/v1.0) (VHITV, vhiview, VHIProbe and this README). Unpack it with LHA.

Three small programs that check a USB (UVC) webcam with AROS master's uvc.class. When uvc.class binds a camera it
creates a VHI driver for it in memory: uvc0.vhi for the first camera, uvc1.vhi for the second, and so on. There is
no driver file to install. If a program says it cannot open uvc0.vhi, uvc.class has not bound the camera: check in
Trident that the camera shows up and is bound to uvc.class.

Run them from a Shell, in the drawer you unpacked them to.

1. VHITV  - the live picture in a window
     VHITV uvc0.vhi
   Shows the camera's name, size and picture. N/P switch input, Q quits.
   Give it the driver name: started without one (or from Workbench) it looks for an older driver name and fails.

2. vhiview - frame rate and CPU time
     vhiview LIST                 the camera's modes (sizes and frame rates)
     vhiview NOWINDOW FRAMES=300  capture without a window; prints frames per second and CPU use
     vhiview                      live picture until the window is closed or Ctrl-C
     vhiview LIB=uvc1.vhi         a second camera

3. VHIProbe - one-frame check
     VHIProbe uvc0.vhi RAM:frame.raw 0
   Opens the camera, grabs one frame and ends with PASS or FAIL. Its input line says "(SYNTHETIC)" for input 0:
   ignore that, it is a leftover label; input 0 is the camera.

Tested 2026-12-20 under QEMU with AROS master (2026-11-30 build) and a USB 3 UVC capture device passed through:
vhiview LIST listed 30 modes, vhiview NOWINDOW captured 30 fps, VHIProbe passed, VHITV showed the live picture.

Please send back what the programs print, and a screenshot of VHITV.

Source
------
vhiview.c    AROS master developer/debug/test/camera/vhiview.c, unchanged
VHITV.c      the live-view client
VHIProbe.c   the one-frame VHI check
LICENSE      the AROS Public License (all three: copyright The AROS Development Team)

VHITV and VHIProbe predate the one-driver-per-camera design in AROS master; give them the driver name (uvc0.vhi).
Built with the x86_64-aros GCC 15.2 cross compiler against an SDK whose vhi.h and uvc_capture.h are identical to
AROS master.
