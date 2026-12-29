# ESP32S3_4WD_Car.py - Low-level hardware driver library for the car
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

    # ==================== Motor Driver ====================
    def Motor_init(self, MOTOR_AIN, MOTOR_AEN, MOTOR_BIN, MOTOR_BEN):
        """Initialise the left/right motor pins and PWM channels"""
        self.ain = Pin(MOTOR_AIN, Pin.OUT)
        self.bin = Pin(MOTOR_BIN, Pin.OUT)

        self.aen = PWM(Pin(MOTOR_AEN), freq=20000)
        self.ben = PWM(Pin(MOTOR_BEN), freq=20000)

        self.aen.duty_u16(0)
        self.ben.duty_u16(0)
    
    def set_motor(self, left_speed, right_speed):
        """Set left/right motor PWM speeds, 0-255"""
        left_speed = max(0, min(255, left_speed))
        right_speed = max(0, min(255, right_speed))
        self.aen.duty_u16(int(left_speed / 255 * 65535))
        self.ben.duty_u16(int(right_speed / 255 * 65535))

    def drive_motors(self, left_speed, right_speed):
        """Differential drive with signed speeds (-255 to 255)"""
        left_speed = max(-255, min(255, left_speed))
        right_speed = max(-255, min(255, right_speed))

        # Left wheel
        if left_speed >= 0:
            self.ain.value(1)
            self.aen.duty_u16(int(left_speed / 255 * 65535))
        else:
            self.ain.value(0)
            self.aen.duty_u16(int(-left_speed / 255 * 65535))

        # Right wheel
        if right_speed >= 0:
            self.bin.value(1)
            self.ben.duty_u16(int(right_speed / 255 * 65535))
        else:
            self.bin.value(0)
            self.ben.duty_u16(int(-right_speed / 255 * 65535))

    def forward(self, left_speed, right_speed):
        """Drive forward"""
        self.ain.value(1)
        self.bin.value(1)
        self.set_motor(left_speed, right_speed)

    def back(self, left_speed, right_speed):
        """Drive backward"""
        self.ain.value(0)
        self.bin.value(0)
        self.set_motor(left_speed, right_speed)

    def left(self, left_speed, right_speed):
        """Turn left (left wheel back/stop, right wheel forward)"""
        self.ain.value(0)
        self.bin.value(1)
        self.set_motor(left_speed, right_speed)

    def right(self, left_speed, right_speed):
        """Turn right (left wheel forward, right wheel back/stop)"""
        self.ain.value(1)
        self.bin.value(0)
        self.set_motor(left_speed, right_speed)

    def stop_motor(self):
        """Stop both motors"""
        self.set_motor(0, 0)
        
    # ==================== Servo Driver ====================
    def Servo_init(self, servo_pin):
        """Initialise the main / pan servo (usually GPIO42)"""
        self.Servo_Pin = PWM(Pin(servo_pin), freq=50)
    
    def Servo_set_angle(self, angle):
        """Set the pan servo angle (0-180 degrees)"""
        angle = max(0, min(180, angle))
        pulse_us = 500 + (angle / 180) * 2000
        duty = int(pulse_us / 20000 * 65535)
        self.Servo_Pin.duty_u16(duty)

    def Claw_Servo_init(self, claw_pin):
        """Initialise the Gripper Servo (usually GPIO11)"""
        self.Claw_Servo_Pin = PWM(Pin(claw_pin), freq=50)

    def Claw_Servo_set_angle(self, angle):
        """Set the Gripper Servo angle (0-180 degrees)"""
        angle = max(0, min(180, angle))
        pulse_us = 500 + (angle / 180) * 2000
        duty = int(pulse_us / 20000 * 65535)
        self.Claw_Servo_Pin.duty_u16(duty)

    # ==================== Buzzer Driver ====================
    def Buzzer_init(self, buzzerPin, rmt_id=0):
        self._buzzer_pin = buzzerPin
        self._rmt_id = rmt_id
        self._rmt = None
        Pin(buzzerPin, Pin.OUT, value=0)

    def Buzzer_tone(self, frequency):
        """Play a continuous square wave at the given frequency"""
        self.Buzzer_off()
        if frequency <= 0:
            return

        half_period = int(500000 / frequency)
        self._rmt = RMT(
            self._rmt_id,
            pin=Pin(self._buzzer_pin),
            clock_div=80,
            idle_level=0
        )
        self._rmt.loop(True)
        self._rmt.write_pulses((half_period, half_period), 1)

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

    # ==================== 8×16 LED Matrix Driver (AiP1640) ====================
    def Matrix_init(self, CLK_PIN, DIN_PIN):
        self.clk = Pin(CLK_PIN, Pin.OUT, value=1)
        self.din = Pin(DIN_PIN, Pin.OUT, value=1)

    def Matrix_iic_start(self):
        """Generate an I2C-like START condition"""
        self.din.value(1)
        time.sleep_us(5)
        self.clk.value(1)
        time.sleep_us(5)
        self.din.value(0)
        time.sleep_us(5)
        self.clk.value(0)
        time.sleep_us(5)

    def Matrix_iic_send(self, data):
        """Send one byte, least significant bit first"""
        for _ in range(8):
            self.clk.value(0)
            time.sleep_us(5)
            if data & 0x01:
                self.din.value(1)
            else:
                self.din.value(0)
            time.sleep_us(5)
            self.clk.value(1)
            time.sleep_us(5)
            data >>= 1
        self.clk.value(0)
        time.sleep_us(5)

    def Matrix_iic_end(self):
        """Generate an I2C-like STOP condition"""
        self.clk.value(0)
        time.sleep_us(5)
        self.din.value(0)
        time.sleep_us(5)
        self.clk.value(1)
        time.sleep_us(5)
        self.din.value(1)
        time.sleep_us(5)

    def Matrix_display(self, matrix_value):
        """Write display RAM and switch the display on (0x8F, maximum brightness)"""
        # Data command: auto-increment the address
        self.Matrix_iic_start()
        self.Matrix_iic_send(0x40)
        self.Matrix_iic_end()

        # Address command: write 16 bytes starting at 0xC0
        self.Matrix_iic_start()
        self.Matrix_iic_send(0xC0)
        for b in matrix_value:
            self.Matrix_iic_send(b)
        self.Matrix_iic_end()

        # Display control: turn on with brightness 0x8F
        self.Matrix_iic_start()
        self.Matrix_iic_send(0x8F)
        self.Matrix_iic_end()
        
    def Matrix_Scroll_display(self, arr):
        for shift in range(16):
            scroll_data = arr[shift:] + arr[:shift]
            self.Matrix_display(scroll_data)
            time.sleep_ms(150)

    # ==================== 5-Channel Line Tracking (PCF8574) ====================
    def Line_init(self, SCL, SDA, port=0):
        self.i2c = I2C(port, scl=Pin(SCL), sda=Pin(SDA), freq=400000)
        self.PCF8574_ADDR = 0x20
        
        self.OUTA_BIT = 4  # Probe A (far left)  -> P4
        self.OUTB_BIT = 0  # Probe B (left)      -> P0
        self.OUTC_BIT = 1  # Probe C (centre)    -> P1
        self.OUTD_BIT = 2  # Probe D (right)     -> P2
        self.OUTE_BIT = 3  # Probe E (far right) -> P3

        # Set all PCF8574 pins as inputs (write 1)
        try:
            self.i2c.writeto(self.PCF8574_ADDR, b'\xFF')
        except Exception as e:
            print("PCF8574 Init Warning:", e)
        
    def Line_get_data(self):
        """Read the probes; 1 means black line detected, 0 means not"""
        try:
            data = self.i2c.readfrom(self.PCF8574_ADDR, 1)[0]
            outa = 1 - ((data >> self.OUTA_BIT) & 1)
            outb = 1 - ((data >> self.OUTB_BIT) & 1)
            outc = 1 - ((data >> self.OUTC_BIT) & 1)
            outd = 1 - ((data >> self.OUTD_BIT) & 1)
            oute = 1 - ((data >> self.OUTE_BIT) & 1)
            return outa, outb, outc, outd, oute
        except Exception:
            return 0, 0, 0, 0, 0

    # ==================== Ultrasonic Ranging ====================
    def Ultrasonic_init(self, TRIG_PIN, ECHO_PIN):
        self.trig = Pin(TRIG_PIN, Pin.OUT, value=0)
        self.echo = Pin(ECHO_PIN, Pin.IN)
        
    def Ultrasonic_measure_distance(self):
        """Measure distance in cm; return 0 on timeout or invalid reading"""
        self.trig.value(0)
        time.sleep_us(2)
        self.trig.value(1)
        time.sleep_us(10)
        self.trig.value(0)

        # Timeout of 25000 us (25 ms)
        duration = time_pulse_us(self.echo, 1, 25000)
        if duration < 0:
            return 0

        distance = duration * 0.034 / 2
        if distance < 2 or distance > 300:
            distance = 0

        return int(distance)