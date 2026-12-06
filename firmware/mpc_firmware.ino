#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>

// import del codice generato da matlab
extern "C" {
  #include "twip_mpc_step.h"
  #include "twip_mpc_step_initialize.h"
}

Adafruit_MPU6050 mpu; // sensore MPU6050 utilizzato

// WI-FI AP 
const char* ssid_ap     = "TWIP_Robot";
const char* password_ap = "12345678";
WebServer server(80);

// Ts in microsecondi
const unsigned long TS_US = 10000;
unsigned long last_time_us = 0;

const float Ts   = 0.01f;
const float PI_F = 3.14159265f;

const bool INVERTI_MOTORI     = true;
const bool INVERTI_ENCODER_SX = true;
const bool INVERTI_ENCODER_DX = false;

const int MIN_PWM = 48;
volatile float OFFSET_PITCH_DEG = 0.0f;
volatile float OFFSET_PITCH_RAD = 0.0f;

const int freqPWM        = 1000;
const int canalePWMA     = 0;
const int canalePWMB     = 1;
const int risoluzionePWM = 8;

const float R_ruota = 0.0325f;
const float V_MAX   = 12.0f;

const float IMPULSI_PER_GIRO  = 374.0f;
const float METRI_PER_IMPULSO = (2.0f * PI_F * R_ruota) / IMPULSI_PER_GIRO;

const float MAX_TILT_RAD      = 0.52f;  // ~30 gradi
const float ARM_TILT_RAD      = 0.045f; // ~2.5 gradi
const float RECOVERY_TILT_RAD = 0.060f; // ~3.5 gradi

// pin motori JGA25 ed encoder associati
const int pin_PWM_SX = 25; 
const int pin_IN1    = 26; 
const int pin_IN2    = 27;

const int pin_PWM_DX = 4; 
const int pin_IN3    = 32; 
const int pin_IN4    = 33;

const int enc_A_SX = 16;
const int enc_B_SX = 17;
volatile long contatore_SX = 0;

const int enc_A_DX = 18;
const int enc_B_DX = 19; 
volatile long contatore_DX = 0;

float y_meas[4] = {0.0f, 0.0f, 0.0f, 0.0f}; // [x, x_dot, theta, theta_dot]
float ref[4]    = {0.0f, 0.0f, 0.0f, 0.0f};

// 
float x_pos             = 0.0f;
float x_vel_lin         = 0.0f;
float x_pitch           = 0.0f;
float x_vel_ang         = 0.0f;
float pos_assoluta_prec = 0.0f;

volatile float target_vel_lin = 0.0f;
volatile float target_turn_V  = 0.0f;
float v_ref_attuale           = 0.0f;

volatile float MAX_SPEED_MS = 0.20f;
volatile float MAX_TURN_V   = 2.5f;

volatile float telemetria_pitch_deg = 0.0f;
volatile float telemetria_vel       = 0.0f;
volatile float telemetria_u_volt    = 0.0f;
volatile bool  sistemaArmato        = false;
volatile unsigned long ultimoComando_ms = 0;

const float alpha_imu  = 0.990f;
const float alpha_vel  = 0.67f;
const float alpha_gyro = 0.49f;

// interfaccia joypad
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="it">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>TWIP Joypad (MPC)</title>
  <style>
    * { box-sizing: border-box; user-select: none; -webkit-user-select: none; }
    body {
      margin: 0; padding: 12px;
      background: #0f172a; color: #f8fafc;
      font-family: system-ui, -apple-system, sans-serif;
      display: flex; flex-direction: column; align-items: center; justify-content: space-between;
      touch-action: none; overflow: hidden; height: 100dvh;
    }
    .top-bar { width: 100%; max-width: 680px; display: flex; flex-direction: column; gap: 8px; }
    .status-bar { display: grid; grid-template-columns: repeat(4, 1fr); gap: 8px; width: 100%; }
    .card { background: #1e293b; padding: 6px; border-radius: 10px; text-align: center; border: 1px solid #334155; }
    .card .label { font-size: 0.65rem; color: #94a3b8; text-transform: uppercase; }
    .card .val { font-size: 1.05rem; font-weight: 700; margin-top: 2px; font-variant-numeric: tabular-nums; }
    .armed { color: #4ade80; }
    .disarmed { color: #f87171; }
    .joypad-area { display: flex; justify-content: space-around; align-items: center; width: 100%; max-width: 680px; flex: 1; gap: 15px; padding: 5px 0; }
    .pad-box { display: flex; flex-direction: column; align-items: center; gap: 6px; }
    .pad-title { font-size: 0.75rem; font-weight: 700; color: #94a3b8; letter-spacing: 0.5px; }
    #throttle-track {
      position: relative; width: 96px; height: 220px;
      background: linear-gradient(180deg, #1e293b 0%, #0f172a 50%, #1e293b 100%);
      border: 3px solid #334155; border-radius: 48px;
      box-shadow: inset 0 0 18px rgba(0,0,0,0.7); touch-action: none;
    }
    .center-line-h { position: absolute; width: 70%; height: 2px; left: 15%; top: 50%; background: #475569; pointer-events: none; }
    #throttle-knob {
      position: absolute; width: 76px; height: 76px; left: 7px; top: 69px;
      background: radial-gradient(circle at 30% 30%, #38bdf8, #0284c7);
      border-radius: 50%; box-shadow: 0 4px 14px rgba(56, 189, 248, 0.5); pointer-events: none;
    }
    #steer-track {
      position: relative; width: 220px; height: 96px;
      background: linear-gradient(90deg, #1e293b 0%, #0f172a 50%, #1e293b 100%);
      border: 3px solid #334155; border-radius: 48px;
      box-shadow: inset 0 0 18px rgba(0,0,0,0.7); touch-action: none;
    }
    .center-line-v { position: absolute; height: 70%; width: 2px; top: 15%; left: 50%; background: #475569; pointer-events: none; }
    #steer-knob {
      position: absolute; width: 76px; height: 76px; top: 7px; left: 69px;
      background: radial-gradient(circle at 30% 30%, #a855f7, #7e22ce);
      border-radius: 50%; box-shadow: 0 4px 14px rgba(168, 85, 247, 0.5); pointer-events: none;
    }
    .controls { width: 100%; max-width: 680px; background: #1e293b; padding: 10px 14px; border-radius: 12px; border: 1px solid #334155; }
    .slider-row { display: flex; justify-content: space-between; align-items: center; font-size: 0.8rem; margin-bottom: 6px; }
    input[type=range] { width: 55%; accent-color: #38bdf8; }
    .btn-row { display: flex; gap: 10px; margin-top: 6px; }
    button { flex: 1; padding: 9px; border: none; border-radius: 8px; font-weight: 700; color: white; background: #ef4444; cursor: pointer; }
    button:active { opacity: 0.8; }
  </style>
</head>
<body>
  <div class="top-bar">
    <div class="status-bar">
      <div class="card"><div class="label">Stato</div><div id="st-arm" class="val disarmed">STOP</div></div>
      <div class="card"><div class="label">Pitch</div><div id="st-pitch" class="val">0.0°</div></div>
      <div class="card"><div class="label">Vel (m/s)</div><div id="st-vel" class="val">0.00</div></div>
      <div class="card"><div class="label">Motori</div><div id="st-volt" class="val">0.0V</div></div>
    </div>
  </div>
  <div class="joypad-area">
    <div class="pad-box">
      <div class="pad-title">AVANTI / INDIETRO</div>
      <div id="throttle-track"><div class="center-line-h"></div><div id="throttle-knob"></div></div>
    </div>
    <div class="pad-box">
      <div class="pad-title">SINISTRA / DESTRA</div>
      <div id="steer-track"><div class="center-line-v"></div><div id="steer-knob"></div></div>
    </div>
  </div>
  <div class="controls">
    <div class="slider-row">
      <span>Vel Max: <strong id="spd-val">0.20 m/s</strong></span>
      <input type="range" id="spd-slider" min="0.08" max="0.40" step="0.02" value="0.20">
    </div>
    <div class="slider-row">
      <span>Trim Pitch: <strong id="trim-val">0.0°</strong></span>
      <input type="range" id="trim-slider" min="-4.0" max="4.0" step="0.1" value="0.0">
    </div>
    <div class="btn-row">
      <button onclick="zeroTrim()" style="background:#475569;">Reset Trim</button>
      <button onclick="emergencyStop()">STOP EMERGENZA</button>
    </div>
  </div>
  <script>
    const tTrack = document.getElementById('throttle-track');
    const tKnob  = document.getElementById('throttle-knob');
    const sTrack = document.getElementById('steer-track');
    const sKnob  = document.getElementById('steer-knob');
    const maxTravel = 68;
    let joyY = 0, joyX = 0, pidY = null, pidX = null, inFlight = false;

    function updateThrottle(clientY) {
      const rect = tTrack.getBoundingClientRect();
      let dy = Math.max(-maxTravel, Math.min(maxTravel, clientY - (rect.top + rect.height / 2)));
      tKnob.style.transform = `translateY(${dy}px)`;
      joyY = -dy / maxTravel;
    }
    tTrack.addEventListener('pointerdown', (e) => { pidY = e.pointerId; tTrack.setPointerCapture(pidY); updateThrottle(e.clientY); });
    tTrack.addEventListener('pointermove', (e) => { if (e.pointerId === pidY) updateThrottle(e.clientY); });
    function releaseThrottle(e) { if (e.pointerId === pidY) { pidY = null; tKnob.style.transform = `translateY(0px)`; joyY = 0; } }
    tTrack.addEventListener('pointerup', releaseThrottle);
    tTrack.addEventListener('pointercancel', releaseThrottle);

    function updateSteer(clientX) {
      const rect = sTrack.getBoundingClientRect();
      let dx = Math.max(-maxTravel, Math.min(maxTravel, clientX - (rect.left + rect.width / 2)));
      sKnob.style.transform = `translateX(${dx}px)`;
      joyX = dx / maxTravel;
    }
    sTrack.addEventListener('pointerdown', (e) => { pidX = e.pointerId; sTrack.setPointerCapture(pidX); updateSteer(e.clientX); });
    sTrack.addEventListener('pointermove', (e) => { if (e.pointerId === pidX) updateSteer(e.clientX); });
    function releaseSteer(e) { if (e.pointerId === pidX) { pidX = null; sKnob.style.transform = `translateX(0px)`; joyX = 0; } }
    sTrack.addEventListener('pointerup', releaseSteer);
    sTrack.addEventListener('pointercancel', releaseSteer);

    setInterval(() => {
      if (inFlight) return;
      inFlight = true;
      fetch(`/cmd?vy=${joyY.toFixed(2)}&vx=${joyX.toFixed(2)}`)
        .then(r => r.json())
        .then(d => {
          const armEl = document.getElementById('st-arm');
          armEl.textContent = d.a ? 'ARMED' : 'STOP';
          armEl.className = 'val ' + (d.a ? 'armed' : 'disarmed');
          document.getElementById('st-pitch').textContent = d.p.toFixed(1) + '°';
          document.getElementById('st-vel').textContent = d.v.toFixed(2);
          document.getElementById('st-volt').textContent = d.u.toFixed(1) + 'V';
        })
        .catch(() => {})
        .finally(() => { inFlight = false; });
    }, 55);

    const spdSlider = document.getElementById('spd-slider');
    const spdVal    = document.getElementById('spd-val');
    spdSlider.addEventListener('input', () => {
      spdVal.textContent = parseFloat(spdSlider.value).toFixed(2) + ' m/s';
      fetch(`/spd?s=${spdSlider.value}`).catch(()=>{});
    });

    const trimSlider = document.getElementById('trim-slider');
    const trimVal    = document.getElementById('trim-val');
    trimSlider.addEventListener('input', () => {
      trimVal.textContent = parseFloat(trimSlider.value).toFixed(1) + '°';
      fetch(`/trim?t=${trimSlider.value}`).catch(()=>{});
    });

    function zeroTrim() { trimSlider.value = 0; trimVal.textContent = '0.0°'; fetch(`/trim?t=0.0`).catch(()=>{}); }
    function emergencyStop() { fetch(`/stop`).catch(()=>{}); }
  </script>
</body>
</html>
)rawliteral";

void IRAM_ATTR isr_encoder_SX() {
  bool b = digitalRead(enc_B_SX);
  if (INVERTI_ENCODER_SX) b = !b;
  if (b == LOW) contatore_SX++;
  else          contatore_SX--;
}

void IRAM_ATTR isr_encoder_DX() {
  bool b = digitalRead(enc_B_DX);
  if (INVERTI_ENCODER_DX) b = !b;
  if (b == LOW) contatore_DX++;
  else          contatore_DX--;
}

void fermaMotori() {
  digitalWrite(pin_IN1, LOW);
  digitalWrite(pin_IN2, LOW);
  digitalWrite(pin_IN3, LOW);
  digitalWrite(pin_IN4, LOW);
  ledcWrite(canalePWMA, 0);
  ledcWrite(canalePWMB, 0);
}

void azzeraEncoder() {
  noInterrupts();
  contatore_SX = 0;
  contatore_DX = 0;
  interrupts();
  x_pos = 0.0f;
  pos_assoluta_prec = 0.0f;
  x_vel_lin = 0.0f;
  v_ref_attuale = 0.0f;
  ref[0] = 0.0f;
  ref[1] = 0.0f;
}

void pilotaSingoloMotore(float v, int pinA, int pinB, int canalePWM) {
  if (INVERTI_MOTORI) v = -v;
  v = constrain(v, -V_MAX, V_MAX);

  float v_abs = fabsf(v);
  if (v_abs <= 0.15f) {
    digitalWrite(pinA, LOW);
    digitalWrite(pinB, LOW);
    ledcWrite(canalePWM, 0);
    return;
  }

  int pwm = map((long)(v_abs * 1000.0f), 150, (long)(V_MAX * 1000.0f), MIN_PWM, 255);
  pwm = constrain(pwm, 0, 255);

  if (v > 0.15f) {
    digitalWrite(pinA, HIGH);
    digitalWrite(pinB, LOW);
  } else {
    digitalWrite(pinA, LOW);
    digitalWrite(pinB, HIGH);
  }
  ledcWrite(canalePWM, pwm);
}

void pilotaMotoriDiff(float u_base_V, float u_turn_V) {
  float v_SX = u_base_V + u_turn_V;
  float v_DX = u_base_V - u_turn_V;
  pilotaSingoloMotore(v_SX, pin_IN1, pin_IN2, canalePWMA);
  pilotaSingoloMotore(v_DX, pin_IN3, pin_IN4, canalePWMB);
}

void taskReteCore0(void * pvParameters) {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid_ap, password_ap);

  server.on("/", []() {
    server.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
    server.send_P(200, "text/html", index_html);
  });

  server.on("/cmd", []() {
    if (server.hasArg("vy") && server.hasArg("vx")) {
      float jy = server.arg("vy").toFloat();
      float jx = server.arg("vx").toFloat();
      target_vel_lin = constrain(jy, -1.0f, 1.0f) * MAX_SPEED_MS;
      target_turn_V  = constrain(jx, -1.0f, 1.0f) * MAX_TURN_V;
      ultimoComando_ms = millis();
    }
    char json[96];
    snprintf(json, sizeof(json),
             "{\"a\":%d,\"p\":%.1f,\"v\":%.2f,\"u\":%.1f}",
             sistemaArmato ? 1 : 0,
             telemetria_pitch_deg,
             telemetria_vel,
             telemetria_u_volt);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
  });

  server.on("/spd", []() {
    if (server.hasArg("s")) {
      MAX_SPEED_MS = constrain(server.arg("s").toFloat(), 0.05f, 0.50f);
    }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/plain", "OK");
  });

  server.on("/trim", []() {
    if (server.hasArg("t")) {
      OFFSET_PITCH_DEG = server.arg("t").toFloat();
      OFFSET_PITCH_RAD = OFFSET_PITCH_DEG * PI_F / 180.0f;
    }
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/plain", "OK");
  });

  server.on("/stop", []() {
    sistemaArmato  = false;
    target_vel_lin = 0.0f;
    target_turn_V  = 0.0f;
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "text/plain", "STOPPED");
  });

  server.begin();

  for (;;) {
    server.handleClient();
    if (millis() - ultimoComando_ms > 600) {
      target_vel_lin = 0.0f;
      target_turn_V  = 0.0f;
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void taskControlloCore1(void * pvParameters) {
  TickType_t xLastWakeTime = xTaskGetTickCount();
  const TickType_t xPeriod = pdMS_TO_TICKS(TS_US / 1000);
  last_time_us = micros();

  for (;;) {
    TickType_t nowTick = xTaskGetTickCount();
    if ((TickType_t)(nowTick - xLastWakeTime) >= xPeriod * 2) {
      xLastWakeTime = nowTick;
    }
    vTaskDelayUntil(&xLastWakeTime, xPeriod);

    unsigned long now_us = micros();
    float dt = (now_us - last_time_us) / 1000000.0f;
    last_time_us = now_us;
    if (dt <= 0.0f || dt > 0.05f) dt = Ts;

    unsigned long t0 = micros();

    // lettura sensori e aggiornamento
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    float angoloAccel_rad       = atan2f(-a.acceleration.x, -a.acceleration.z);
    float tassoGiroscopio_rad_s = -g.gyro.y;

    x_pitch = alpha_imu * (x_pitch + tassoGiroscopio_rad_s * dt) + (1.0f - alpha_imu) * angoloAccel_rad;
    float pitch_effettivo = x_pitch - OFFSET_PITCH_RAD;
    x_vel_ang = alpha_gyro * x_vel_ang + (1.0f - alpha_gyro) * tassoGiroscopio_rad_s;

    noInterrupts();
    long impulsi_SX = contatore_SX;
    long impulsi_DX = contatore_DX;
    interrupts();

    float impulsi_medi = (impulsi_SX + impulsi_DX) / 2.0f;
    float pos_assoluta = impulsi_medi * METRI_PER_IMPULSO;

    float dx = pos_assoluta - pos_assoluta_prec;
    pos_assoluta_prec = pos_assoluta;

    float vel_lin_grezza = dx / dt;
    x_vel_lin = alpha_vel * x_vel_lin + (1.0f - alpha_vel) * vel_lin_grezza;
    x_pos = pos_assoluta;

    // auto-arming: arma solo quando il robot viene raddrizzato (< 2.5°)
    if (!sistemaArmato) {
      if (fabsf(pitch_effettivo) < ARM_TILT_RAD) {
        azzeraEncoder();
        twip_mpc_step_initialize(); // resetta lo stimatore interno MPC prima di partire
        sistemaArmato = true;
      } else {
        fermaMotori();
        telemetria_pitch_deg = pitch_effettivo * 180.0f / PI_F;
        telemetria_vel       = x_vel_lin;
        telemetria_u_volt    = 0.0f;
        continue;
      }
    }

    v_ref_attuale = 0.72f * v_ref_attuale + 0.28f * target_vel_lin;
    if (fabsf(target_vel_lin) < 0.001f && fabsf(v_ref_attuale) < 0.002f) {
      v_ref_attuale = 0.0f;
    }

    y_meas[0] = x_pos;           // [m]
    y_meas[1] = x_vel_lin;       // [m/s]
    y_meas[2] = pitch_effettivo; // [rad]
    y_meas[3] = x_vel_ang;       // [rad/s]

    ref[0] += v_ref_attuale * dt;
    ref[1]  = v_ref_attuale;    
    ref[2]  = 0.0f;
    ref[3]  = 0.0f;

    // sicurezza caduta: spegni i motori se il robot supera ~30° (0.52 rad)
    if (fabsf(y_meas[2]) > MAX_TILT_RAD) {
      sistemaArmato = false;
      fermaMotori();
      azzeraEncoder();
      twip_mpc_step_initialize(); // evita windup dell'osservatore MPC durante la caduta
      telemetria_pitch_deg = pitch_effettivo * 180.0f / PI_F;
      telemetria_vel       = x_vel_lin;
      telemetria_u_volt    = 0.0f;
      continue;
    }

    // calcola la tensione di controllo con la funzione MPC
    float u_volt = twip_mpc_step(y_meas, ref);

    // conversione u_volt [-12, 12]V in PWM
    if (sistemaArmato) {
      pilotaMotoriDiff(u_volt, target_turn_V);
    } else {
      fermaMotori();
      u_volt = 0.0f;
    }

    telemetria_pitch_deg = pitch_effettivo * 180.0f / PI_F;
    telemetria_vel       = x_vel_lin;
    telemetria_u_volt    = u_volt;

    unsigned long exec_us = micros() - t0;
    
    //Serial.printf("u=%.2f V | exec=%lu us\n", u_volt, exec_us);
  }
}

void setup() {
  Serial.begin(115200);

  Wire.begin();
  OFFSET_PITCH_RAD = OFFSET_PITCH_DEG * PI_F / 180.0f;

  pinMode(pin_IN1, OUTPUT);
  pinMode(pin_IN2, OUTPUT);
  pinMode(pin_IN3, OUTPUT);
  pinMode(pin_IN4, OUTPUT);

  ledcSetup(canalePWMA, freqPWM, risoluzionePWM);
  ledcAttachPin(pin_PWM_SX, canalePWMA);
  ledcSetup(canalePWMB, freqPWM, risoluzionePWM);
  ledcAttachPin(pin_PWM_DX, canalePWMB);
  fermaMotori();

  pinMode(enc_A_SX, INPUT_PULLUP);
  pinMode(enc_B_SX, INPUT_PULLUP);
  pinMode(enc_A_DX, INPUT_PULLUP);
  pinMode(enc_B_DX, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(enc_A_SX), isr_encoder_SX, RISING);
  attachInterrupt(digitalPinToInterrupt(enc_A_DX), isr_encoder_DX, RISING);

  if (!mpu.begin()) {
    Serial.println("Errore: MPU-6050 non trovato!");
    while (1) delay(10);
  }
  Wire.setClock(400000);

  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setGyroRange(MPU6050_RANGE_250_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ); 

  delay(300);

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  x_pitch = atan2f(-a.acceleration.x, -a.acceleration.z);

  // inizializzazione memoria statica per mpc
  twip_mpc_step_initialize();

  xTaskCreatePinnedToCore(taskReteCore0, "TaskWebCore0", 8192, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(taskControlloCore1, "TaskMPCCore1", 16384, NULL, 2, NULL, 1);

  //Serial.println("Joypad Wi-Fi MPC pronto -> Apri http://192.168.4.1");
}

void loop() {
  vTaskDelay(portMAX_DELAY);
}