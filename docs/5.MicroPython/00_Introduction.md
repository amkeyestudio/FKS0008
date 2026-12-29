## 5.1 Downloading the resources

The MicroPython resource pack contains the sample programs and the board-level library used in this course. Download it first.

Resource pack: [MicroPython Resources](./MicroPython_Resource.zip)

Unzip it to find three folders: `codes/` (sample programs by lesson), `Extended Tutorial Codes/` (AI-vision extension projects), and `lib/` (board libraries).

### 5.1.1 For Windows

**Operating System: Windows 10**

Enter [Thonny IDE official](https://thonny.org) to download the Thonny for Windows version. 

![1101](./media/thonny-1-1789957334188-1.png)

![1102](./media/thonny-2-1789957334188-2.png)

### 5.1.2 For macOS

Download the macOS installer from the [Thonny official site](https://thonny.org), open the `.pkg` file and follow the prompts to install Thonny. Then connect the ESP32S3 board with a USB cable, select its serial port in **Run → Select Interpreter**, and continue with Section 5.3 to flash the MicroPython firmware.

![1103](./media/thonny-3-1789957334189-6.png)

![1104](./media/thonny-4-1789957334189-3.png)

## 5.2 Installing Thonny

Thonny supports two installation methods:

- Thonny+Python package

  Python IDE and Thonny are packaged together and can be directly installed and used. It is fast and easy so is recommended for beginners. There are also two ways to install this package:

  - Installer

    ![1201](./media/thonny-5-1789957334189-4.png)

  - Portable variant

    ![1202](./media/thonny-6-1789957334189-5.png)

- Thonny only

  Thonny is actually a package of python. When the user already has a python environment, click `pip install thonny` to install Thonny only, which is more suitable for developers.

  ![1203](./media/thonny-7-1789957334189-7.png)

Please download the corresponding version according to your requirements.

### 5.2.1 Installer

Download the app according to your operating system. Here we demonstrate under <span style="background:#ff0;color:#000">64bit Windows 10</span> to download `Installer with 64-bit Python 3.10`.

(1) Click ![1204](./media/thonny-8-1789957334189-8.png) and you will see “Select Setup Install Mode”. Choose **Install for me only**.

![1205](./media/thonny-9-1789957334189-9.png)

(2) **Next**.

![1206](./media/thonny-10-1789957334189-10.png)

(3) Tick **I accept the agreement** and Click **Next**.

![1207](./media/thonny-11-1789957334189-11.png)

(4) The default installation path is in Disk C. You may click **Browse...** to choose another disk. And then click **Next**.

![1208](./media/thonny-12-1789957334189-12.png)

(5) By default, a shortcut to the program is created in the Start menu folder. Click **Browse...** to set another path for the shortcut and **Next**.

![1209](./media/thonny-13-1789957334189-13.png)

(6) Tick **Create desktop icon** and **Next**.

![1210](./media/thonny-14-1789957334189-14.png)

(7) Install.

![1211](./media/thonny-15-1789957334189-15.png)

(8) “**Finish**”!

![1212](./media/thonny-16-1789957334189-16.png)

(9) Back to the desktop and start Thonny to choose a language.

![1213](./media/thonny-17-1789957334189-17.png)

(10) Done.

![1214](./media/thonny-18-1789957334189-18.png)

### 5.2.2 Portable Variant

Download the portable version of Thonny according to your operating system. Here we demonstrate under <span style="background:#ff0;color:#000">64bit Windows 10</span> to download the portable package (no installation required).

(1) Click ![1105](./media/thonny-19-1789957334189-19.png) to start Thonny and choose a language.

![1213](./media/thonny-17-1789957334189-17.png)

(2) Done.

![1214](./media/thonny-18-1789957334189-18.png)

## 5.3 Flashing the MicroPython Firmware

The board ships without MicroPython firmware, so it must be flashed once before Thonny can connect. Install the CH34x driver first (Section 3.1), otherwise no port appears.

1. Connect the board to the computer with a USB cable.
2. Open **Tools → Options → Interpreter**, select `MicroPython (ESP32)` and the board's COM port.
3. Click **Install or update MicroPython (esptool)**. Select `ESP32-S3`, variant `Espressif • ESP32-S3`, version `1.28.0`, check **Erase all flash before installing**, then click **Install**.
4. When it finishes, click the green connect button. The Shell prints `MicroPython v1.28.0 ... ESP32S3` when the board is ready.

## 5.4 Board-Level Libraries

The tutorials import `ESP32S3_4WD_Car`, plus `ESP32S3_4WD_Car_Football` for Lesson 8 Experiment 2, and `aicam.py` and `ir_rx/` for the vision and infrared lessons. Copy these from the resource pack's `lib/` folder onto the board: in Thonny's Files panel, enter the board's `lib` directory and upload the files. The `ir_rx` folder must be uploaded whole, not expanded.

To make the board run your code on power-on, save it as `main.py` in the board root.

## 5.5 Troubleshooting

**No COM port in Thonny.** Install the CH34x driver (Section 3.1) and use a data cable. The port disappears and reappears when you unplug and replug the board.

**Firmware flash fails.** Select the correct serial port and hold BOOT during flashing. Re-flash with **Erase all flash** checked.

**`ImportError: no module named 'ESP32S3_4WD_Car'`.** The library is not on the board. Upload `ESP32S3_4WD_Car.py` to `/lib` or the root.

**REPL shows garbled text.** Set Thonny's REPL baud rate to **115200**.

**The board does not run `main.py` on power-on.** The file must be in the board root, not a subfolder. Stop the running program before saving.
