// Shimmer Reverb for Patch.init()
//CV1 = 


#include "DaisyDuino.h"

DaisyHardware hw;
Switch toggle;

size_t num_channels;
float sample_rate;
bool state;

ReverbSc DSY_SDRAM_BSS verb;
PitchShifter ps;
PitchShifter ps2;
PitchShifter ps3;

static float dryLevel, wetLevel, cv1, cv2, ps_level, send;

float CtrlVal(uint8_t pin) {
  analogReadResolution(16);
  return (analogRead(pin)) / 65535.f;
}

void callback(float **in, float **out, size_t size) {
  float dryL, dryR, verbL, verbR, shiftedL, shiftedR, shiftedL2, shiftedR2, shiftedL3, shiftedR3;

  for (size_t i = 0; i < size; i++) {
    dryL = in[0][i];
    dryR = in[1][i];


    if(state == HIGH){
    shiftedL = ps.Process(dryL);
    shiftedR = ps.Process(dryR);
    shiftedL2 = ps2.Process(dryL);
    shiftedR2 = ps2.Process(dryR);
  
    shiftedL3 = ps3.Process(dryL);
    shiftedR3 = ps3.Process(dryR);
    } else {
      shiftedL = 0;
      shiftedR = 0;
      shiftedL2 = 0;
      shiftedR2 = 0;
      shiftedL3 = 0;
      shiftedR3 = 0;
    }
    verb.Process(dryL + shiftedL * ps_level + shiftedL2 * ps_level + shiftedL3 * ps_level * 0.5f, dryR + shiftedR * ps_level + shiftedR2 * ps_level + shiftedR3 * ps_level * 0.5f, &verbL, &verbR);

    out[0][i] = (dryL * dryLevel) + verbL * wetLevel;
    out[1][i] = (dryR * dryLevel) + verbR * wetLevel;
  }
}

void setup() {
  hw = DAISY.init(DAISY_PATCH_SM, AUDIO_SR_48K);
  num_channels = hw.num_channels;
  sample_rate = DAISY.get_samplerate();

  /* Initialize the switch
     - Set to 1khz update rate
     - Invert switch signal
	 - We'll read the switch on pin B7
     - Set the input pin as a pullup
    */
  toggle.Init(1000, true, PIN_PATCH_SM_B8, INPUT_PULLUP);

  verb.Init(sample_rate);
  verb.SetFeedback(0.95f);
  verb.SetLpFreq(18000.0f);

  ps.Init(sample_rate);
  ps.SetTransposition(12.0f);

  ps2.Init(sample_rate);
  ps2.SetTransposition(24.0f);

  ps3.Init(sample_rate);
  ps3.SetTransposition(5.0f);

  wetLevel = 0.1f;
  DAISY.begin(callback);
}

void loop() {
  /** Debounce the switch */
  toggle.Debounce();
  /** Get the current toggle state */
  state = toggle.Pressed();

  cv1 = 1 - CtrlVal(PIN_PATCH_SM_CV_5);
  cv2 = 1 - CtrlVal(PIN_PATCH_SM_CV_6);
  dryLevel = CtrlVal(PIN_PATCH_SM_CV_1);
  wetLevel = CtrlVal(PIN_PATCH_SM_CV_2);
  ps_level = constrain(cv2 + (CtrlVal(PIN_PATCH_SM_CV_4)), 0.f, 1.f);
  verb.SetFeedback(0.8f + constrain(cv1 + (CtrlVal(PIN_PATCH_SM_CV_3)), 0.f, 1.f) * .199f);
}
