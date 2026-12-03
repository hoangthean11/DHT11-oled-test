#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <utility>

#define SCRW 128 // OLED display width, in pixels
#define SCRH 64 // OLED display height, in pixels
#define TIMEOUT -922337203685477580

// Declaration for an SSD1306 display connected to I2C (SDA, SCL pins)
Adafruit_SSD1306 dp1(SCRW, SCRH, &Wire, -1);
DHT dht1(4, DHT11);

using namespace std;

// system val, task
const int number_of_task = 6;
int type = 0;
unsigned long long task_timing[number_of_task] = {500000,        // update display
                                                  2000000,  // dht11
                                                  0,        // get button
                                                  500000,   // build graph
                                                  10000,    // update page
                                                  500000};    // dp1.display()

unsigned long long cycle[number_of_task] = {0, 
                                            0, 
                                            0, 
                                            0, 
                                            0,
                                            0};

unsigned long long task_delay[number_of_task] = 
{0, 
0, 
150000,  // button
0, 
300000,  // update page
0}; 

bool task_check_timing[number_of_task];
int update_pages_button = 14;
unsigned long long last_time_update_page = 0;
unsigned long long T = 0, INTERVAL = 0;

// DHT11 val
  double temp, humid;
  int state_dht11;

// graph val
  double graph[130];
  int graph_pointer;

// button val
  const int number_of_button = 1;
  bool buttons[100]; // button state
  int button_pins[number_of_button] = {14};
  int button_delay = task_delay[2]; // ms
  unsigned long long button_last_pressed_time[100] = {0};

// global fuction / task
// system
  void check_timing();
  void update_pages();

// display
  void build_graph();
  void update_display();
  void refresh_display();
  void print_ribbon(String s);

// dht11
  void dht11_get();

// buttons
  void get_button();


// type 0 => dht
// type 1 => temp graph
// type 2 => hello world

void setup() {
  Serial.begin(9600);
  Wire.setClock(200000);

  if(!dp1.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { // Address 0x3D for 128x64
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }

  dht1.begin();
  delay(500);

  dp1.clearDisplay();
  dp1.fillScreen(BLACK);
  dp1.setTextWrap(false); // no wrapping
  pinMode(update_pages_button, INPUT_PULLUP);

  print_ribbon("[INITIALIZING]");
  dp1.display();
  dp1.startscrollleft(0, 15);

  delay(3000);
  dp1.stopscroll();
}


void check_timing() {
  for (int id = 0; id < number_of_task; id ++) {
    if (micros() - cycle[id] >= task_timing[id] || micros() < cycle[id]) { // truong hop dac biet neu micro tran so
      cycle[id] = micros();
      task_check_timing[id] = 1;
    }
    else task_check_timing[id] = 0;
  }
}

void update_pages() {
  if (!task_check_timing[4]) return;
  
  if (buttons[update_pages_button]) {
    if (micros() - last_time_update_page < task_delay[4] + task_timing[4]) return;
    
    type = (type + 1) % 3;
    last_time_update_page = micros();
  }
}

void dht11_get() {
  if (!task_check_timing[1]) {
    state_dht11 = 0; // timeout
    return;
  }
  double t, h;
  t = h = 0;

  t = dht1.readTemperature();
  h = dht1.readHumidity();

  // Serial.println(temp);
  // Serial.println(humid);
  // Serial.println();

  if ((!isnan(t)) && (!isnan(h))) {
    // Serial.println(temp);
    // Serial.println(humid);
    // Serial.println();
    temp = t;
    humid = h;

    state_dht11 = 1; // reading ok
    return;
  }

  state_dht11 = -1; // error read
}

void build_graph() {
  if (!task_check_timing[3]) return;

  if ((isnan(temp)) || (isnan(humid)) || state_dht11 == -1) {
    return;
  }

  graph[graph_pointer ++] = temp;
  graph_pointer %= 128;
}

void update_display() {
  if (!task_check_timing[0]) return;
  if (type == 0) {
    // dht11

    if ((isnan(temp)) || (isnan(humid)) || state_dht11 == -1) {
      dp1.clearDisplay();
      print_ribbon("DHT11 Sensor ERROR"); // 20 char max
      // dp1.display();
      return;
    }

    if (temp == TIMEOUT || humid == TIMEOUT) return;

    dp1.clearDisplay();
    print_ribbon("DHT11 Sensor reading"); // 20 char max


    dp1.setTextColor(WHITE, BLACK);
    dp1.setCursor(2, 16 + 4 - 1);
    dp1.println("Temp: " + String(temp) + " *");
    dp1.println("Humid: " + String(humid) + " %");
    dp1.println(String(INTERVAL) + "Hz"); // time for 1 refresh 
  }
  else if (type == 1) {
    dp1.clearDisplay();
    print_ribbon("Temperature Graph");

    dp1.drawLine(graph_pointer, 16, graph_pointer, 127, WHITE);
    dp1.setCursor(graph_pointer + 2, 16 + 2);
    dp1.setTextColor(WHITE);

    dp1.print(String(temp) + " *");

    for (int i = 0; i < 128; i ++) {
      int y = 64 - (1.0*(graph[i] - 20) / (10) * (64 - 16));

      y = max(16, min(y, 63));

      // Serial.print(String(y) + " " + String(graph[i]) + "\n");
      // Serial.println();

      dp1.drawPixel(i, y, WHITE);
    }

    // dp1.display();
  }
  else {
    dp1.clearDisplay();
    dp1.fillScreen(WHITE);
    // dp1.display();
  }
}

void refresh_display() {
  if (!task_check_timing[5]) return;
  dp1.display();
}

void get_button() {
  for (int id = 0; id < number_of_button; id ++) {
    if (!task_check_timing[2]) continue;
    bool k = !digitalRead(button_pins[id]);
    // Serial.println(String(button_pins[id]) + " " + String(k));

    if (k == 1) {
      if (micros() - button_last_pressed_time[button_pins[id]] <= button_delay + task_timing[2]) continue;

      button_last_pressed_time[button_pins[id]] = micros();
      buttons[button_pins[id]] = 1;
    }
    else {
      buttons[button_pins[id]] = 0;
    }

  }

}

void print_ribbon(String s) {
  dp1.setCursor(2,4);
  dp1.fillRect(0,0,128, 15, WHITE);
  dp1.setTextColor(BLACK, WHITE);
  dp1.setTextSize(1);
  dp1.print(s); // print the ribbon
}

void loop() {
  T = micros();
  check_timing();
  dht11_get();
  get_button();
  build_graph();
  update_pages();
  update_display();
  refresh_display();
  INTERVAL = (1000000 / (micros() - T + 1));
  // Serial.println();
}
