#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <utility>

#define SCRW 128 // OLED display width, in pixels
#define SCRH 64 // OLED display height, in pixels
#define TIMEOUT -9223372036854775808

// Declaration for an SSD1306 display connected to I2C (SDA, SCL pins)
Adafruit_SSD1306 dp1(SCRW, SCRH, &Wire, -1);
DHT dht1(4, DHT11);

using namespace std;

int type = 0;
unsigned long long task_timing[4] = {0, 2000000, 0, 500000};
unsigned long long cycle[4] = {0, 0, 0, 0};
int graph[128], graph_pointer;

void print_ribbon(String s);
pair<double, double> dht11_get();
void update_display();
bool get_button(int pin);
void build_graph();
bool check_timing(int id) {
  if (micros() - cycle[id] >= task_timing[id] || micros() < cycle[id]) { // truong hop dac biet neu micro tran so
    cycle[id] = micros();
    return 1;
  }
  else return 0;
}


// type 0 => dht
// type 1 => temp graph
// type 2 => hello world

void setup() {
  Serial.begin(9600);

  if(!dp1.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { // Address 0x3D for 128x64
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }

  dp1.clearDisplay();
  dp1.fillScreen(BLACK);
  dp1.setTextWrap(false); // no wrapping
  pinMode(14, INPUT_PULLUP);

  print_ribbon("[INITIALIZING]");
  dp1.display();
  dp1.startscrollleft(0, 15);
  dht1.begin();

  delay(2000);
  dp1.stopscroll();
}

pair<double, double> dht11_get() {
  if (!check_timing(2)) return {TIMEOUT, TIMEOUT};
  double temp, humid;
  temp = humid = 0;

  temp = dht1.readTemperature();
  humid = dht1.readHumidity();

  // Serial.println(temp);
  // Serial.println(humid);
  // Serial.println();

  if ((!isnan(temp)) && (!isnan(humid))) {
    // Serial.println(temp);
    // Serial.println(humid);
    // Serial.println();
    return {temp, humid};
  }
  return {NAN, NAN};
}

void build_graph() {
  if (!check_timing(3)) return;
  double temp, humid;
  pair<double, double> th = dht11_get();

  temp = th.first;
  humid = th.second;

  if ((isnan(temp)) || (isnan(humid))) {
    return;
  }

  if (temp == TIMEOUT || humid == TIMEOUT) return;
  graph[graph_pointer ++] = temp;
  graph_pointer %= 128;
}

void update_display() {
  if (!check_timing(0)) return;
  if (type == 0) {
    // dht11
    double temp, humid;
    pair<double, double> th = dht11_get();

    temp = th.first;
    humid = th.second;

    if ((isnan(temp)) || (isnan(humid))) {
      dp1.clearDisplay();
      print_ribbon("DHT11 Sensor ERROR"); // 20 char max
      dp1.display();
      return;
    }

    if (temp == TIMEOUT || humid == TIMEOUT) return;

    dp1.clearDisplay();
    print_ribbon("DHT11 Sensor reading"); // 20 char max


    dp1.setTextColor(WHITE, BLACK);
    dp1.setCursor(2, 16 + 4 - 1);
    dp1.println("Temp: " + String(temp) + " *");
    dp1.println("Humid: " + String(humid) + " %");
    dp1.display();
  }
  else if (type == 1) {
    dp1.clearDisplay();
    print_ribbon("Temperature Graph");

    dp1.drawLine(graph_pointer, 16, graph_pointer, 127, WHITE);
    for (int i = 0; i < 128; i ++) {
      int y = 128 - (1.0*(graph[i] - 10) / (20) * 100);

      // Serial.print(String(y) + " ");
      // Serial.println();

      dp1.drawPixel(i, y, WHITE);
    }

    dp1.display();
  }
  else {
    dp1.clearDisplay();
    dp1.fillScreen(WHITE);
    dp1.display();
  }
}

bool get_button(int pin) {
  if (!check_timing(2)) return 0;
  if (!digitalRead(pin)) delay(200);
  return !digitalRead(pin);
}

void print_ribbon(String s) {
  dp1.setCursor(2,4);
  dp1.fillRect(0,0,128, 15, WHITE);
  dp1.setTextColor(BLACK, WHITE);
  dp1.setTextSize(1);
  dp1.print(s); // print the ribbon
}

void loop() {
  update_display();
  if (get_button(14)) {
    type = (type + 1) % 3;
    delay(1000);
  }
  build_graph();
  // Serial.println(get_button(14));
}