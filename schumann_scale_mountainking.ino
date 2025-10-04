/*
Arduino Schumann Resonance Melody Player
- Uses Schumann's resonance (7.83 Hz) as the base frequency
- Potentiometer controls integer multipliers from 1x to 50x (7.83 Hz to 391.5 Hz base)
- Entire melody scales proportionally to preserve musical intervals
- Safety limit prevents buzzer from exceeding 1000 Hz maximum
- LCD displays base frequency and exact Schumann multiplier
- Button toggles melody playback on/off
*/
#include <LiquidCrystal.h>

// Pin definitions
#define POTENTIOMETER A0
#define BUZZER_PIN 7
#define PLAY_BUTTON 2

LiquidCrystal lcd(13, 12, 11, 10, 9, 8);

// Musical notes in Hz (based on standard 440Hz tuning)
float melodyNotes[] = {
  // First melody (52 items)
  220.00, 246.94, 261.63, 293.66, 329.63, 261.63, 329.63, 311.13, 246.94, 311.13, 293.66, 233.08, 293.66,
  220.00, 246.94, 261.63, 293.66, 329.63, 261.63, 329.63, 440.00, 392.00, 329.63, 261.63, 329.63, 392.00,
  220.00, 246.94, 261.63, 293.66, 329.63, 261.63, 329.63, 311.13, 246.94, 311.13, 293.66, 233.08, 293.66,
  220.00, 246.94, 261.63, 293.66, 329.63, 261.63, 329.63, 440.00, 392.00, 329.63, 261.63, 329.63, 392.00,

  // Second melody (48 items)
  329.63, 369.99, 415.30, 440.00, 493.88, 415.30, 493.88, 523.25, 415.30, 523.25, 493.88, 415.30, 493.88,
  329.63, 369.99, 415.30, 440.00, 493.88, 415.30, 493.88, 523.25, 415.30, 523.25, 493.88,
  329.63, 369.99, 415.30, 440.00, 493.88, 415.30, 493.88, 554.37, 415.30, 554.37, 493.88, 415.30, 493.88,
  329.63, 369.99, 415.30, 440.00, 493.88, 415.30, 493.88, 523.25, 415.30, 523.25, 493.88
};

// Timing settings for note durations
float playbackSpeed = 1.1;
int baseDuration = 250;  // Base duration in milliseconds
int quarterNote = baseDuration * playbackSpeed;
int halfNote = baseDuration * playbackSpeed * 2;
int wholeNote = baseDuration * playbackSpeed * 4;

// Note durations array (matches the melody notes above)
int noteDurations[] = {
  //First melody section (repeated twice)
  quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, halfNote, quarterNote, quarterNote, halfNote, quarterNote, quarterNote, halfNote,
  quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, wholeNote,
  //First melody section (second time)
  quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, halfNote, quarterNote, quarterNote, halfNote, quarterNote, quarterNote, halfNote,
  quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, wholeNote,
  //Second melody section (repeated twice)
  quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, halfNote, quarterNote, quarterNote, halfNote, quarterNote, quarterNote, halfNote,
  quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, halfNote, quarterNote, quarterNote, halfNote, wholeNote,
  //Second melody section (second time)
  quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, halfNote, quarterNote, quarterNote, halfNote, quarterNote, quarterNote, halfNote,
  quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, quarterNote, halfNote, quarterNote, quarterNote, halfNote, wholeNote
};

int totalNotes = 100;  // Total notes: 52 (first melody) + 48 (second melody) = 100

// Timing variables for melody playback
unsigned long lastNoteTime = 0;
int currentNoteIndex = 0;
bool noteIsPlaying = false;

// Button control variables
bool melodyIsPlaying = false;
bool lastButtonReading = HIGH;
bool stableButtonState = HIGH;
unsigned long lastButtonChangeTime = 0;
const unsigned long buttonDebounceDelay = 50;

// Schumann resonance frequency and note limits in Hz
const float schumannFrequency = 7.83;
const float highestNoteInMelody = 554.37;
const float lowestNoteInMelody = 220.00;

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(PLAY_BUTTON, INPUT_PULLUP);
  lcd.begin(16, 2);
  lcd.print("Mountain King");
}

void loop() {
  unsigned long currentTime = millis();

  // Read potentiometer value (0-1023)
  int potentiometerValue = analogRead(POTENTIOMETER);

  // Map potentiometer to exactly 50 discrete integer steps (1 to 50)  
  // Create 50 equal segments in the pot range (0-1023)
  int maxSafeMultiplier = 50;
  int schumannMultiplier = map(potentiometerValue, 0, 1023, 1, maxSafeMultiplier + 1);
  schumannMultiplier = constrain(schumannMultiplier, 1, maxSafeMultiplier);

  // Calculate base frequency and scaling
  float baseFrequency = schumannFrequency * schumannMultiplier; // 7.83Hz x N
  float melodyScaling = baseFrequency / lowestNoteInMelody; // Use low note as ref and find the scale ratio of the current base
  
  // Buzzer safety check: limit scaling if needed, but keep display showing integer
  if (baseFrequency * (highestNoteInMelody / lowestNoteInMelody) > 1000) {
    melodyScaling = 1000.0 / highestNoteInMelody;  // Limit actual playback scaling
  }

  // Update LCD display - show clean integer multiplier (1x, 2x, 3x...)
  lcd.setCursor(0, 1);
  lcd.print(baseFrequency, 1);
  lcd.print("Hz (");
  lcd.print(schumannMultiplier);
  lcd.print("x)   ");

  // Handle button press with debouncing to prevent false triggers
  int buttonReading = digitalRead(PLAY_BUTTON); //Button returns HIGH or LOW (My button setup is pullup so by default it is high)
  if (buttonReading != lastButtonReading) { // Did the value returned from button change? (Did you press?)
    lastButtonChangeTime = currentTime; // If yes, save the time of last change
  }
  
  if ((currentTime - lastButtonChangeTime) > buttonDebounceDelay) {  // Duration passed since last button state change > 50 ms ?
    if (buttonReading == LOW && stableButtonState == HIGH) { // If the button state is ON and the last state was OFF
      melodyIsPlaying = !melodyIsPlaying;  // Toggle play/stop
      if (melodyIsPlaying) currentNoteIndex = 0;  // Restart from beginning each time the melody starts
    }
    stableButtonState = buttonReading; // Save the returned value, it is stable cuz 50ms has passed - Confirmed trusted state
  }
  lastButtonReading = buttonReading; // What did I read from Button last loop? - To detect if something changed with the condition above

  // Play melody if enabled
  if (melodyIsPlaying) {
    if (!noteIsPlaying) { // There is no note that still plays so no overlap will happen
      if (currentNoteIndex >= 0 && currentNoteIndex < totalNotes) { // Bounds check: prevent accessing array outside valid range (0-99)
        float currentNoteFrequency = melodyNotes[currentNoteIndex] * melodyScaling; // Calculate the scaled frequency for current note
        tone(BUZZER_PIN, currentNoteFrequency); // Output the scaled note with the hardware
        noteIsPlaying = true; // Used to prevent overlaps
        lastNoteTime = currentTime; // Save the "NOW" to check if the note has completed its duration later
      }
    }
    
    // Check if current note duration is finished
    // Has the current note played for its full duration?
    if (noteIsPlaying && (currentTime - lastNoteTime >= noteDurations[currentNoteIndex])) { 
      noTone(BUZZER_PIN); // Stop the current note
      currentNoteIndex++;  // Move to next note
      
      if (currentNoteIndex >= totalNotes) {
        currentNoteIndex = 0;  // If all notes played, restart to the first note
      }
      noteIsPlaying = false; // Used to prevent overlaps
    }
  } else {
    // Stop any currently playing note when melody is stopped/paused
    if (noteIsPlaying) {
      noTone(BUZZER_PIN);
      noteIsPlaying = false; // Used to prevent overlaps
    }
  }
}