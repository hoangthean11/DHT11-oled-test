# DHT11-oled-test
A small test for displaying and graphing temperature and humidity on an oled screen.
Implement non-blocking system for multitasking on ESP32

Each program has a timing between each interval. 
If current time - last event time >= interval -> reset last event time -> activate task

ESP32
DHT11
OLED screen I2C SSD1306 128x64

ESP32 
GPIO 4 -> DHT11 data
GPIO 21 -> OLED SDA -> data line
GPIO 22 -> OLED SCL -> clock line


Future update:
Add more sensors, generalize the task management system, add another oled screen.
