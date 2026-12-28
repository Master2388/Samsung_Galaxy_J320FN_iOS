# Camera: what is known, and the plan

State: 28 December 2026. **Both sensors answer with the expected IDs (`485B`, `5E30`) from TWRP; there is no picture yet.** The main camera's address is `37`, the front camera's `10`. Read on the Mac: Samsung's public kernel (GPL-2.0, branch 3.10.100 for the
J3 2016), the device tree rev05, the stock firmware's camera library, and iOS's own camera software.

## The hardware

| Part | Main camera | Front camera | Source |
|---|---|---|---|
| Sensor | Samsung S5K4H5YC | Samsung S5K5E3YX | kernel (`sensor_power_sharkl_j3xlte.c`), camera library |
| Picture | 3264 x 2448 (8 megapixels) | 2576 x 1932 (5 megapixels) | camera library; the only full mode of each |
| Data lines | 4 | 2 | camera library |
| Output | raw, 10 bits, one colour per point | the same | camera library |
| ID in register 0 | `485B` | `5E30` | camera library |
| Address on I2C bus 0 | `37` or `10`, not certain | `10`, not certain | camera library |
| Reset | GPIO 44 | GPIO 45 | device tree |
| Autofocus | yes, motor supply `vddcammot` | none | kernel |
| Supplies | 2.8 V, 1.2 V, 1.8 V, 2.8 V for the motor; 24 MHz clock | 2.8 V, 1.2 V, 1.8 V; 24 MHz clock | kernel |

On the chip, the picture passes the camera receiver (`0x60c00000`), then either goes straight to memory or first through the image processor
(ISP, `0x60a00000`), and through the camera unit (DCAM, `0x60800000`, interrupt 45), which can also scale.

**Better than with GPS:** the switching on, the receiver, the camera unit and the image processor's registers are all in public source. Only the
sensors' register lists (134 to 144 values for the full picture) and the colour tuning are in Samsung's closed library. The lists can
be read from it; they stay out of this repository, like all vendor files.

## The iOS side

- The Camera app talks to `mediaserverd`. There, Apple's plug-in `H4ISP.mediacapture` drives the image processor of the iPhone 4s through the kernel
  driver `AppleH4CamIn`, which this phone cannot use.
- The plug-in has clear edges: a device and its streams, each with "copy property", "set property", "start" and "stop", and a table of about a
  hundred properties. Pictures are handed on as shared surfaces.
- The most promising way: our own device and stream in place of Apple's, in `libj3media.dylib`, which already runs inside `mediaserverd`. Our kernel part fills the pictures.
- Today `mediaserverd` skips its camera preparation on purpose (`no_preload`), because it stopped the program.

## Plan

1. **Do the sensors answer?** (TWRP, **ready, not run**) `tools/camera/id_test.sh` switches each sensor on through Samsung's driver, reads its ID and switches it off. No picture is taken.
2. **First raw picture in TWRP**: the sensor's list, receiver and camera unit straight to memory, turned into a picture on the Mac.
3. **Test picture in the Camera app**: our own device and stream in `mediaserverd` deliver colour bars. This shows whether the iOS side works, without any hardware.
4. **Own driver in our kernel**: the same as step 2 under iOS, first small and slow.
5. **Colours and brightness**: the image processor, exposure, white balance.
6. **Photos** saved and opened in Photos; then autofocus, front camera, flash.
7. **Video** needs the hardware video coder, a separate piece of work.

Steps 2 and 3 do not depend on each other. Hard parts: brightness and colour tuning, the many properties iOS asks for, and memory (one raw picture of the main camera is 10 to 16 MB).

Privacy: test pictures stay on the phone and the Mac and are never put on GitHub without permission.
