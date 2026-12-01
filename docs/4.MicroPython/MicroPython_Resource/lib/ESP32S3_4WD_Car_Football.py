# ESP32S3_4WD_Car_Football.py - Car hardware driver library with the web page, for the Soccer Smart Car
from machine import Pin, PWM, I2C, time_pulse_us
from esp32 import RMT
import time

class Keyes_ESP32S3_4WD:
    
    # Note frequencies (low to high)
    NOTES = [
        262, 294, 330, 349, 392, 440, 494,        # Low octave Do-Si
        523, 587, 659, 698, 784, 880, 988,        # Middle octave Do-Si
        1047, 1175, 1319, 1397, 1568, 1760, 1967  # High octave Do-Si
    ]
    
    """
    Motor driver
    """
    def Motor_init(self, MOTOR_AIN, MOTOR_AEN, MOTOR_BIN, MOTOR_BEN):
        # Create direction control pins and set them as outputs
        self.ain = Pin(MOTOR_AIN, Pin.OUT)
        self.bin = Pin(MOTOR_BIN, Pin.OUT)

        # Create PWM objects at 20 kHz
        self.aen = PWM(Pin(MOTOR_AEN), freq=20000)
        self.ben = PWM(Pin(MOTOR_BEN), freq=20000)

        # Start with duty cycle 0 so the motors are stopped
        self.aen.duty_u16(0)
        self.ben.duty_u16(0)
    
    def set_motor(self,left_speed, right_speed):
        """Set left/right motor PWM speeds, 0-255"""
        # Clamp the speed to 0-255
        left_speed = max(0, min(255, left_speed))
        right_speed = max(0, min(255, right_speed))
        # Map 0-255 linearly onto duty_u16 0-65535
        self.aen.duty_u16(int(left_speed / 255 * 65535))
        self.ben.duty_u16(int(right_speed / 255 * 65535))

    def forward(self,left_speed, right_speed):
        """Drive forward: both wheels turn forward"""
        self.ain.value(1)                # Left direction pin high, forward
        self.bin.value(1)                # Right direction pin high, forward
        self.set_motor(left_speed, right_speed)

    def back(self,left_speed, right_speed):
        """Drive backward: both wheels turn backward"""
        self.ain.value(0)                # Left direction pin low, reverse
        self.bin.value(0)                # Right direction pin low, reverse
        self.set_motor(left_speed, right_speed)

    def left(self,left_speed, right_speed):
        """Turn left: left wheel stops, right wheel forward"""
        self.ain.value(0)                # Left direction pin low (stop/reverse)
        self.bin.value(1)                # Right direction pin high, forward
        self.set_motor(left_speed, right_speed)

    def right(self,left_speed, right_speed):
        """Turn right: left wheel forward, right wheel stops"""
        self.ain.value(1)                # Left direction pin high, forward
        self.bin.value(0)                # Right direction pin low (stop/reverse)
        self.set_motor(left_speed, right_speed)

    def stop_motor(self):
        """Stop the motors: set speed to 0"""
        self.set_motor(0, 0)
        
    """
    Servo driver
    """
    def Servo_init(self, servo_pin):
        # Create a 50 Hz PWM object (standard servo control frequency)
        self.Servo_Pin = PWM(Pin(servo_pin), freq = 50)
    
    def Servo_set_angle(self, angle):
        """Set the servo angle, 0-180 degrees"""
        # Clamp the angle to protect the servo from its mechanical limits
        if angle < 0:
            angle = 0
        if angle > 180:
            angle = 180

        # Work out the pulse width in microseconds
        # 0 degrees = 500 us, 180 degrees = 2500 us, linear mapping
        pulse_us = 500 + (angle / 180) * 2000

        # Convert the pulse width into a PWM duty cycle
        # Period is 20 ms = 20000 us, duty_u16 ranges 0-65535
        duty = int(pulse_us / 20000 * 65535)

        # Output the duty cycle to turn the servo to the requested angle
        self.Servo_Pin.duty_u16(duty)
        
        
    """
    Buzzer driver
    """
    def Buzzer_init(self, buzzerPin, rmt_id=0):
        self._buzzer_pin = buzzerPin
        self._rmt_id = rmt_id
        self._rmt = None
        Pin(buzzerPin, Pin.OUT, value=0)   # Silent at power-on

    def Buzzer_tone(self, frequency):
        """Play a continuous square wave at the given frequency"""
        self.Buzzer_off()

        if frequency <= 0:
            return

        # RMT 1MHz
        # 1 tick = 1us
        half_period = int(500000 / frequency)

        self._rmt = RMT(
            self._rmt_id,
            pin=Pin(self._buzzer_pin),
            clock_div=80,
            idle_level=0
        )

        # High and low each last half_period us
        self._rmt.loop(True)

        self._rmt.write_pulses(
            (half_period, half_period),
            1
        )
        

    def Buzzer_off(self):
        if self._rmt is not None:
            self._rmt.loop(False)
            self._rmt.deinit()
            self._rmt = None
        Pin(self._buzzer_pin, Pin.OUT, value=0)

    def Buzzer_play(self, frequency, duration):
        self.Buzzer_tone(frequency)
        time.sleep_ms(duration)
        self.Buzzer_off()
        time.sleep_ms(10)
        
    def Buzzer_play_Do(self):
        self.Buzzer_play(262, 500)
        
    def Buzzer_play_Re(self):
        self.Buzzer_play(294, 500)
        
    def Buzzer_play_Mi(self):
        self.Buzzer_play(330, 500)
        
    def Buzzer_play_Fa(self):
        self.Buzzer_play(349, 500)
        
    def Buzzer_play_Sol(self):
        self.Buzzer_play(392, 500)
        
    def Buzzer_play_La(self):
        self.Buzzer_play(440, 500)
        
    def Buzzer_play_Si(self):
        self.Buzzer_play(494, 500)

    def Buzzer_play_Music(self, notes, meter):
        for i in range(len(notes)):          
            if 1 <= notes[i] <= len(self.NOTES):
                self.Buzzer_play(self.NOTES[notes[i] - 1], meter[i] * 200)
        
    
    """
    8x16 LED matrix driver
    """
    def Matrix_init(self, CLK_PIN, DIN_PIN):
        # Create the CLK pin as an output, initially high
        self.clk = Pin(CLK_PIN, Pin.OUT, value=1)
        # Create the DIN pin as an output, initially high
        self.din = Pin(DIN_PIN, Pin.OUT, value=1)

    def Matrix_iic_start(self):
        """START condition: DIN falls while CLK is high (I2C-like)"""
        self.clk.value(1)                # Pull CLK high
        time.sleep_us(3)                 # Wait 3 microseconds
        self.din.value(1)                # Pull DIN high
        time.sleep_us(3)                 # Wait 3 microseconds
        self.din.value(0)                # Pull DIN low, creating a falling edge
        time.sleep_us(3)                 # Wait 3 microseconds

    def Matrix_iic_send(self, data):
        """Send one byte: change DIN while CLK is low, latch while CLK is high"""
        for _ in range(8):               # Repeat 8 times, one byte
            self.clk.value(0)            # Pull CLK low, prepare data
            time.sleep_us(3)              # Wait 3 microseconds
            if data & 0x01:               # Check whether the lowest bit is 1
                self.din.value(1)        # If 1, pull DIN high
            else:
                self.din.value(0)        # If 0, pull DIN low
            time.sleep_us(3)              # Wait 3 microseconds
            self.clk.value(1)             # Pull CLK high, latch the data
            time.sleep_us(3)              # Wait 3 microseconds
            data >>= 1                    # Shift right, ready for the next bit

    def Matrix_iic_end(self):
        """STOP condition: DIN rises while CLK is high (I2C-like)"""
        self.clk.value(0)                # Pull CLK low
        time.sleep_us(3)                 # Wait 3 microseconds
        self.din.value(0)                # Pull DIN low
        time.sleep_us(3)                 # Wait 3 microseconds
        self.clk.value(1)                # Pull CLK high
        time.sleep_us(3)                 # Wait 3 microseconds
        self.din.value(1)                # Pull DIN high, creating a rising edge
        time.sleep_us(3)                 # Wait 3 microseconds

    def Matrix_display(self, matrix_value):
        """Write 16 bytes of pattern data into the AiP1640 display RAM"""
        # Step 1: send data command 0x40, write mode with auto-increment
        self.Matrix_iic_start()                 # Send START
        self.Matrix_iic_send(0x40)              # Send command 0x40
        self.Matrix_iic_end()                   # Send STOP

        # Step 2: send address command 0xC0, start at display address 0
        self.Matrix_iic_start()                 # Send START
        self.Matrix_iic_send(0xC0)              # Send command 0xC0

        # Step 3: send the 16 bytes of pattern data
        for b in matrix_value:      # Walk through the byte sequence
            self.Matrix_iic_send(b)             # Send one byte at a time
        self.Matrix_iic_end()                   # Send STOP

        # Step 4: send display control command, turn on at maximum brightness
        self.Matrix_iic_start()                 # Send START
        self.Matrix_iic_send(0x8A)              # Send command 0x8A
        self.Matrix_iic_end()                   # Send STOP
        
    def Matrix_Scroll_display(self, arr):
        for shift in range(16):     # Repeat 16 times, one position per frame
            # Rotate the smile array left to create a scrolling effect
            scroll_data = arr[shift:] + arr[:shift]  # Slice and join to rotate left
            self.Matrix_display(scroll_data)                  # Show the rotated frame
            time.sleep_ms(150)                           # Smaller value scrolls faster

        

    
    """
    Line tracking sensor reader
    """
    
    def Line_init(self, SCL, SDA):
        self.i2c = I2C(0, scl=Pin(SCL), sda=Pin(SDA), freq=100000)
        # PCF8574 I2C address (default 0x20)
        self.PCF8574_ADDR = 0x20
        
        # Map the 5 probes onto the PCF8574 bits P0-P4
        self.OUTA_BIT = 4  # Probe A (far left)  -> P4
        self.OUTB_BIT = 0  # Probe B (left)      -> P0
        self.OUTC_BIT = 1  # Probe C (centre)    -> P1
        self.OUTD_BIT = 2  # Probe D (right)     -> P2
        self.OUTE_BIT = 3  # Probe E (far right) -> P3

        # Initialise the PCF8574: write 0xFF to set all pins high (input mode)
        self.i2c.writeto(self.PCF8574_ADDR, b'\xFF')
        
    def Line_get_data(self):
        data = self.i2c.readfrom(self.PCF8574_ADDR, 1)[0]
        
        # Extract each probe state (1 = high level, 0 = low level)
        outa = 1 - ((data >> self.OUTA_BIT) & 1)
        outb = 1 - ((data >> self.OUTB_BIT) & 1)
        outc = 1 - ((data >> self.OUTC_BIT) & 1)
        outd = 1 - ((data >> self.OUTD_BIT) & 1)
        oute = 1 - ((data >> self.OUTE_BIT) & 1)
        return outa, outb, outc, outd, oute

    
    
    """
    Ultrasonic sensor reader
    """
    def Ultrasonic_init(self, TRIG_PIN, ECHO_PIN):
        # Create the Trig pin as an output, initially low
        self.trig = Pin(TRIG_PIN, Pin.OUT, value=0)
        # Create the Echo pin as an input
        self.echo = Pin(ECHO_PIN, Pin.IN)
        
    def Ultrasonic_measure_distance(self):
        """Measure once in cm; return 0 on timeout or out-of-range"""
        # Step 1: pull Trig low, ready to fire
        self.trig.value(0)
        # Wait 2 microseconds for the signal to settle
        time.sleep_us(2)

        # Step 2: send a 10 microsecond high pulse to trigger the sensor
        self.trig.value(1)
        time.sleep_us(10)
        self.trig.value(0)

        # Step 3: measure how long the Echo pin stays high
        # time_pulse_us waits for the level, then measures its duration in us
        # Arguments: pin object, level to wait for (1 = high), timeout in us
        # Timeout is 30000 us (30 ms), roughly 5 metres
        duration = time_pulse_us(self.echo, 1, 30000)

        # On timeout duration is -2, so return 0
        if duration < 0:
            return 0

        # Step 4: calculate the distance
        # Sound travels about 0.034 cm per microsecond
        # Divide by 2 because the sound travels out and back
        distance = duration * 0.034 / 2

        # Outside 2 cm - 300 cm the reading is unreliable
        if distance < 2 or distance > 300:
            distance = 0

        # Return the distance in centimetres
        return int(distance)
    
    """
    Infrared receiver
    """
# INDEX_HTML - Web page content served by the Soccer Smart Car web server
# All HTML, CSS and JavaScript live here; the main program only imports it

INDEX_HTML = """<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<style>
body{font-family:Arial;text-align:center;background:#f4f4f4;margin:10px}
.card{background:#fff;border-radius:12px;padding:10px;max-width:500px;margin:auto}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:10px}
button{height:80px;font-size:22px;border:none;border-radius:12px;color:#fff}
.f{background:#4CAF50}.b{background:#F44336}.l{background:#FF9800}
.r{background:#2196F3}.s{background:#666}.x{background:#009688}.v{background:#9C27B0}
</style>
</head>
<body>
<div class="card">
<h2>ESP32 Smart Car</h2>
<p>Ultrasonic:<span id="d">0</span> cm</p>
<p id="st">Waiting for command</p>
<div class="grid">
<button class="x" onclick="cmd('claw_open')">Open</button>
<button class="f" onmousedown="cmd('forward')" onmouseup="cmd('stop')" ontouchstart="cmd('forward')" ontouchend="cmd('stop')">↑</button>
<button class="x" onclick="cmd('claw_close')">Close</button>

<button class="l" onmousedown="cmd('left')" onmouseup="cmd('stop')" ontouchstart="cmd('left')" ontouchend="cmd('stop')">←</button>
<button class="s" onclick="cmd('stop')">■</button>
<button class="r" onmousedown="cmd('right')" onmouseup="cmd('stop')" ontouchstart="cmd('right')" ontouchend="cmd('stop')">→</button>

<button class="b" style="grid-column:2" onmousedown="cmd('backward')" onmouseup="cmd('stop')" ontouchstart="cmd('backward')" ontouchend="cmd('stop')">↓</button>
</div>
</div>
<script>
function cmd(c){
    document.getElementById('st').innerText=c;
    fetch('/cmd?move='+c);
}
setInterval(()=>{
    fetch('/distance').then(r=>r.text()).then(t=>d.innerText=t);
},1000);
</script>
</body>
</html>
"""