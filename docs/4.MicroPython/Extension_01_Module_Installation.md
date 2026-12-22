# 1. Module Installation

## 1.4 AI Vision Module Installation

The TinyVision AI vision module can be fitted in two ways. Choose the one that matches your parts.

### Method A — Frame Mount

The module is fitted into a yellow frame, which is then mounted on the camera holder with four black standoffs.

![Method A step 1](./media/vision_mount_A_1.jpg)

![Method A step 2](./media/vision_mount_A_2.jpg)

![Method A step 3](./media/vision_mount_A_3.jpg)

1. Place the module into the yellow frame with the lens facing forward.
2. Align the four frame holes with the posts on the camera holder.
3. Insert the four black standoffs and tighten them evenly.
4. Check that the lens is clear of the gripper and the car body.

### Method B — Direct Mount

The module is fixed directly on top of the blue camera holder with two black standoffs.

![Method B step 1](./media/vision_mount_B_1.jpg)

![Method B step 2](./media/vision_mount_B_2.jpg)

1. Align the two holes on the module with the two posts on the camera holder.
2. Insert the black standoffs and tighten them so the module sits firmly on top.
3. Make sure the camera lens faces forward and is not blocked.

## 1.5 Wiring Check

- The gripper servo signal wire goes to **GPIO 11**.
- The TinyVision module connects to the serial port on **GPIO 17 (TX)** and **GPIO 18 (RX)** at 9600 baud.
- Power off the car before plugging in or unplugging either module.

**Wiring for Method A (frame mount):**

![Wiring for Method A](./media/A-1.jpg)

**Wiring for Method B (direct mount):**

![Wiring for Method B](./media/B-1.jpg)

**Shared wiring point for both methods** — the module plugs into the UART port on the expansion board:

![Shared wiring point](./media/A-B.jpg)
