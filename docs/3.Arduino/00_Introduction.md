# 3.1 Software Setup (Arduino)

This chapter prepares your computer and the board. It is not a lesson — once you can upload the test program in Section 3.3, go straight to Lesson 1.

## 3.1.1 Downloading the resources

The Arduino resource pack contains all the example code and libraries used in this course. Download it first — every lesson depends on it.

:download:`Click to download <./Arduino_Resource.zip>`

Unzip it to find two folders: `Codes/` (sample programs grouped by lesson) and `lib/` (third-party libraries).

## 3.1.2 Installing Arduino IDE

### 3.1.2.1 For Windows

Arduino official:[Software | Arduino](https://www.arduino.cc/en/software/)

Arduino has versions for Windows, macOS and Linux (as shown below); make sure you download the one that matches your computer.

![](./media/a2.png)

Here,  we will take Windows system as an example to introduce how to download and install it. Two versions are provided for Windows: for installing and for downloading(a zipped file, no need to install).

![a3](./media/a3.png)

Click **JUST DOWNLOAD** to download the software. 

### 3.1.2.2 For macOS

Its download method is similar to the Windows.

![](./media/a4.png)

Follow the prompts to install.

### 3.1.2.3 Steps

1.Save the .exe file downloaded from the software page to your hard drive and simply run the file .

![a5](./media/a5.png)

2.Read the License Agreement and agree it.

![a6](./media/a6.png)

3.Choose the installation options.

![a7](./media/a7.png)

4.Choose the install location.

![a8](./media/a8.png)

5.Click finish and run Arduino IDE

![a9](./media/a9.png)

## 3.1.3 Board configuration

Open Arduino IDE and click “Tools” → “Board”. But we cannot find ESP32, so we need to install it manually.

![a30](./media/a30.png)

**Installation Steps of the ESP32:**

Open Arduino IDE.

Click “**File → Preferences**”, add the link `https://espressif.github.io/arduino-esp32/package_esp32_index.json` in Additional boards manager URLs and click **OK**.

![a31](./media/a31.png)

Select the icon of board manager to open the board options.

![a32](./media/a32.png)

Search for **ESP32** in the search box and install the latest version. You can check its process in the lower right corner. **During installation, keep the network stable. If the installation fails, repeat the above steps.**

<span style="color:red; font-size:20px;">Note: We adopt ESP32 version 3.2.0 in this tutorial. Please keep it consistent to avoid code incompatibilities.</span>

![a33](./media/a33.png)

Installed:

![a34](./media/a34.png)

![](./media/a35.png)

1. **File** - includes new Sketch, open Sketch, open recently used code, open sample code, close the IDE, save code, preferences, advanced Settings, etc.
2. **Edit** - includes copy, paste, automatic formatting, font size, etc. (shortcut keys are recommended).
3. **Sketch** - includes verify\compile, upload code, import library and so on.
4. **Tools** - The most important two are development board and port.
5. **Help** - Views the IDE version and official reference documents.
6. **Open Serial Plotter** - displays serial data in a method of line graph
7. **Open Serial Monitor** - opens the Serial Monitor tool, as a new tab in the console.
8. **Verify** - compiles your code to your Arduino Board.
9. **Verify / Upload** - compiles and uploads your code to your Arduino Board.
10. **Sketchbook** - here you will find all of your sketches locally stored on your computer. Additionally, you can sync with the Arduino Cloud, and also obtain your sketches from the online environment.
11. **Boards Manager** - install or remove Arduino Boards .
12. **Library Manager** - browse through thousands of Arduino libraries or import local libraries
13. **Debugger** - test and debug programs in real time.
14. **Search** - search for keywords in your code.
15. **Code editing area**
16. **IDE prompt area** (Uploading fails or succeeds) & **Serial monitor display area**

Connect the board to your computer via the USB cable.

![image-20260921094335825](./media/image-20260921094335825.png)



Select the corresponding ESP32 board model in Arduino IDE. Here choose **ESP32S3 Dev Module**.

![image-20260921095313307](./media/image-20260921095313307.png)



Choose COM port. You may check your port number at Device Manager. If there are many COM ports, unplug the cable of board to see which port disappears. Then that one is the port ready to use. If there is no COM port, please check whether driver is installed.

![](./media/a10.png)

Herein, our COM port is COM3. Click “Tools” → “Port” → “COM3”.

![image-20260921095921269](./media/image-20260921095921269.png)



When the board is connected, both of these places appear its model. Here we provide a sample code that prints “Hello Keyestudio!” once per second in the serial monitor.

Copy and paste the following code to Arduino IDE.

```c
/*
  keyestudio 
  Print “Hello Keyestudio!”
  http://www.keyestudio.com
*/
void setup() {  
    // put your setup code here, to run once:
    Serial.begin(9600);  //Set the serial port baud rate to 9600
}

void loop() {  
    // put your main code here, to run repeatedly:
    Serial.println("Hello Keyestudio!");  //Serial port printing
 	delay(1000);  //Delay of 1 second
}
```

![image-20260921100722896](./media/image-20260921100722896.png)

Click ![a40](./media/a40.png) to compile and upload code. Two prompts will appear after upload is successful:

![image-20260921100949785](./media/image-20260921100949785.png)

After that, click ![a42](./media/a42.png) to show serial monitor and set baud rate to 9600. You will see “Hello Keyestudio!” on the monitor.

![](./media/a43.png)

1. **Toggle Auto-scroll** - Sets whether the prints scroll automatically
2. **Toggle Timestamp** - Sets whether to display print time
3. **Clear Output** - Clears printed messages
4. **Serial Input**
5. **Serial Output Format**
6. **Baud Rate** - Sets the baud rate you need
7. **Printing Window**

> **About the baud rate (9600 → 115200)**: This first test program uses `Serial.begin(9600)`, so set the Serial Monitor to **9600** to see `Hello Keyestudio!`. Later lessons switch to `Serial.begin(115200)` — a faster rate that suits the ESP32S3's Wi-Fi debugging output. Whenever you open the Serial Monitor, match its bottom-right baud rate to the `Serial.begin(...)` value in that lesson's code: **9600 here, 115200 from the Wi-Fi lessons onward**. A mismatch shows garbled text.

Now that you’re familiar with the steps of uploading code, please continue to learn how to import libraries to Arduino IDE. They are indispensable, as the IDE will report an error if library files are not added.

## 3.1.4 Installing libraries

### 3.1.4.1 What are Libraries?

A library is a collection of codes, and it facilitates the connection of sensors, displays and modules. 

For instance, the LiquidCrystal_I2C library simplifies the communication with LCD1602 display. Moreover, hundreds of libraries are available on Internet. In the reference, in-built and manually-added libraries are listed.

When you see “No such file or directory”, oops, libraries are missing! For instance, we do not include LiquidCrystal_I2C before uploading related codes:

![a44](./media/a44.png)

### 3.1.4.2 How to Install the Libraries?

We still take LiquidCrystal_I2C as an example.

Click **Sketch > Include Library > Add .ZIP Library...**

![a45](./media/a45.png)

Select the zipped files you need and click ok to add a library. If success, the message bar will show “**Library installed**”.

![a46](./media/a46.png)

![a47](./media/a47.png)

**Operation demo:**

![a48](./media/a48.gif)

For how to install libraries, macOS and Windows are the same.

## 3.1.5 Troubleshooting

**No port appears in Tools → Port.** The CH34x driver is not installed, or the USB cable is power-only. Install the driver from Section 1.6, then use a data cable. On Windows the port reads `USB-SERIAL CH340 (COMx)`; on macOS `/dev/cu.wchusbserial*`.

**The ESP32 package will not install.** Boards Manager needs an internet connection. Check the connection, restart the IDE, and retry; if a newer version fails to compile, remove it and install 3.2.0.

**Upload fails with a timeout or sync error.** Select `ESP32S3 Dev Module` and the CH340 port, close other serial monitors, and hold BOOT while uploading if the error repeats.

**The Serial Monitor shows garbage characters.** The baud rate does not match `Serial.begin()`. Set the monitor to **115200** for the lessons.

**A sketch fails with "class not found" or "no such file".** A library is missing. Install `ESP32Servo.zip`, `IRremote.zip`, and `PCF8574_library-master.zip` from the resource pack with **Add .ZIP Library**, then restart the IDE.
