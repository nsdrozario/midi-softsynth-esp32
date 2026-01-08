#include <BLEMIDI_Transport.h>
#include <hardware/BLEMIDI_ESP32_NimBLE.h>

BLEMIDI_CREATE_INSTANCE("esp32", MIDI)

extern "C" {
  #include <softsynth.h>
  #include <synth_handler.h>
}

#include <Arduino.h>
#include <driver/i2s.h>

synth_t synth;

unsigned long frame_counter = 0;
const float invMillion = 1.f/1000000.f;
const float SAMPLE_RATE_PERIOD_FLOAT = 1.f/22050.f;
static const i2s_port_t i2s_num = I2S_NUM_0; // i2s port number
static const i2s_config_t i2s_config = {
    .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX),
    .sample_rate = 22050,
    .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
    .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
    .communication_format = (i2s_comm_format_t)(I2S_COMM_FORMAT_I2S | I2S_COMM_FORMAT_I2S_MSB),
    .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,       // high interrupt priority
    .dma_buf_count = 8,                             // 8 buffers
    .dma_buf_len = 1024,                            // 1K per buffer, so 8K of buffer space
    .use_apll=0,
    .tx_desc_auto_clear= true, 
    .fixed_mclk=-1    
};

static const i2s_pin_config_t pin_config = {
    .bck_io_num = GPIO_NUM_5,
    .ws_io_num = GPIO_NUM_4,
    .data_out_num = GPIO_NUM_18,
    .data_in_num = I2S_PIN_NO_CHANGE
};



void setup() {

  pinMode(GPIO_NUM_33, INPUT_PULLUP);
  pinMode(GPIO_NUM_23, INPUT_PULLUP);
  pinMode(2, OUTPUT);
  
  Serial.begin(115200);
  MIDI.begin(MIDI_CHANNEL_OMNI);

  // put your setup code here, to run once:
  synth_setup(&synth);

  BLEMIDI.setHandleConnected(OnConnected);
  BLEMIDI.setHandleDisconnected(OnDisconnected);

  MIDI.setHandleNoteOn(OnNoteOn);
  MIDI.setHandleNoteOff(OnNoteOff);

  i2s_driver_install(i2s_num, &i2s_config, 0, NULL);   //install and start i2s driver
  i2s_set_pin(i2s_num, &pin_config);
  // i2s_set_sample_rates(i2s_num, 22050); //set sample rates
  // i2s_driver_uninstall(i2s_num); //stop & destroy i2s driver

  

}

void OnNoteOn(byte channel, byte note, byte velocity) {
  digitalWrite(2, HIGH);
  note_on(&synth, note);
}

void OnNoteOff(byte channel, byte note, byte velocity) {
  digitalWrite(2, LOW);
  note_off(&synth, note);
}

void OnConnected() {
  Serial.println("device connected");
  digitalWrite(2, HIGH);
}

void OnDisconnected() {
  Serial.println("device disconnected");
  digitalWrite(2, LOW);
}

int16_t buf[1024];
int counter = 0;
 
unsigned long dt = 0;
unsigned long t = 0;
unsigned long t0 = 0;
bool is_on = true;


struct event_note {
   unsigned char pitch;
   float time;
};

// Only if you want to hardcode something that can be played back on device
// without a MIDI stream
event_note events_note_on[] = {
};
event_note events_note_off[] = {
};
const unsigned long size_note_on = 0;
const unsigned long size_note_off = 0;


unsigned long note_on_index = 0;
unsigned long note_off_index = 0;

bool play_debounce = false;
float play_timer = 0;
const unsigned long play_timer_max = 500000;

bool playing_preloaded = false;

float note_timer = 0;

void loop() {
  MIDI.read();

  unsigned long now = micros();
  if (t == 0) t = now;
  dt = now - t;
  t0 += dt;
  t = now;

  // if (digitalRead(GPIO_NUM_33) == LOW) {
  //   for (int i = 0; i < 128; i++) {
  //     note_off(&synth, i);
  //   }
  //   for (int i = 0; i < NUM_VOICES; i++)
  //     osc_off(&(synth.voices[i]));
  // }

  if (play_debounce) {
    play_timer += dt;
    if (play_timer >= play_timer_max) {
      play_timer = 0;
      play_debounce = false;
    }
  }

  if (digitalRead(GPIO_NUM_23) == LOW && !play_debounce) {
    playing_preloaded = !playing_preloaded;
    note_on_index = 0;
    note_off_index = 0;
    for (int i = 0; i < NUM_VOICES; i++) {
      synth.voices[i].envelope.state = OFF;
      synth.voices[i].time = 0;
      synth.voices[i].envelope.time = 0;
    }
    note_timer = 0;
    play_debounce = true;
    Serial.println("update playback: ");
    Serial.println(playing_preloaded);
  }

  if (playing_preloaded) {
    note_timer += (dt * invMillion);
    if (note_on_index < size_note_on && note_timer >= events_note_on[note_on_index].time) {
      note_on(&synth, events_note_on[note_on_index].pitch);
      note_on_index++;
    }
    if (note_off_index < size_note_off && note_timer >= events_note_off[note_off_index].time) {
      note_off(&synth, events_note_off[note_off_index].pitch);
      note_off_index++;
    }
    if (note_off_index >= size_note_off && note_on_index >= size_note_on) {
      // playing_preloaded = false;
      note_on_index = 0;
      note_off_index = 0;
      note_timer = 0;
    }
  }

  // Testing shows that creating a sample takes 2 microseconds most of the time
  synth_loop(&synth, SAMPLE_RATE_PERIOD_FLOAT);
  int16_t out_sample = (int16_t) ((1 << 15) * synth.out_sample * 0.1);
  buf[counter++] = out_sample;
  
  if (counter >= 1024) {
    size_t bytes_written;
    i2s_write(I2S_NUM_0, buf, sizeof(int16_t) * 1024, &bytes_written, portMAX_DELAY);
    // Serial.println(bytes_written);
    counter = 0;
  }

}
