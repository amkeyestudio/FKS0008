# 1. Module Installation

## 1.1 AI Vision Module Installation

**⚠️The TinyVision AI vision module is not included in the FKS0008 kit and must be purchased separately.**

The TinyVision AI vision module is fitted into a yellow frame, which is then mounted on the camera holder with four black standoffs.

![Module installation step 1](./media/vision_mount_A_1.jpg)

![Module installation step 2](./media/vision_mount_A_2.jpg)

![Module installation step 3](./media/vision_mount_A_3.jpg)

1. Place the module into the yellow frame with the lens facing forward.
2. Align the four frame holes with the posts on the camera holder.
3. Insert the four black standoffs and tighten them evenly.
4. Check that the lens is clear of the gripper and the car body.

## 1.2 Wiring Check

- The gripper servo signal wire goes to **GPIO 11**.
- The TinyVision module connects to the serial port on **GPIO 17 (TX)** and **GPIO 18 (RX)** at 9600 baud.
- Power off the car before plugging in or unplugging either module.

![Module wiring](./media/A-1.jpg)

The module plugs into the UART port on the expansion board:

![UART wiring point](./media/A-B.jpg)
