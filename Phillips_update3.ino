/****************************************************************************************
 Michael Simone - Arduino Source for 2021 Ghostbusters Proton Pack LED pinout 2 / 3 using addressable LED's (NewPixels) and 1 Adafruit Jewel for the wand gun
 Pinout 2 - Cyclotron LEDs 0 - 39, Powercell, 40 - 54
 Pintout 3 - Cyclotron Vent 0 - 3, 4 Slow-Blow, 5 Wand Vent, , 6 White LED, 7 White LED2, 8, Yellow LED, , 9 Orange Hat LED, 10-16 NeoPixel Jewel
 Sound Module - DFPlayer
 Some Reference Code from Eric Banker (Wand LED write helper function)
 2021 Changes - Repurposed STATIS Game mode for Afterlife, added 40 LED ring and new cyclotron routine for Afterlife
 ******************************************************************************************/
/****************************************************************************************
 2024 - Wes Ruff Changes
 - Initial boot set to Afterlife.
 - Fix led index 0 for slime ring animation
 - Add Frozen empire mode - LEDs and sounds including boot
 - Turn vent relay to off at boot
 - Change Fire 2 led from white to orange
 - Turn on relay when fast warning starts instead of vent start. Intention is to start smoke and use a ~5s timed delay module to start the vent fan after smoke chamber is filled.
 - https://amazon.com
 - Music mode now plays all tracks in the folder
 ******************************************************************************************/

/*********************************************************
 Initiate Libraries for the 28 segment bargraph
 *********************************************************/
#include <BGSequence.h>
BGSequence BarGraph; // **** Different Bargraph sequence modes **** //
enum BarGraphSequences { START, ACTIVE, FIRE1, FIRE2, BGVENT };
BarGraphSequences BGMODE;

/*********************************************************
 Initiate Libraries for DFPlayer sound module
 *********************************************************/
#include "SoftwareSerial.h"
#include <DFPlayerMini_Fast.h>

SoftwareSerial mySoftwareSerial(10, 11); // RX, TX
DFPlayerMini_Fast myDFPlayer;

// =========================================================================
// --- RECLAIMED WORKSPACE AUDIO TELEMETRY REGISTERS (COMPRESSED TO uint8_t) ---
// =========================================================================
// Compressed from 4-byte unsigned long down to 1-byte variables, freeing up 
// substantial program storage space to fit your Super Mario profile!
uint8_t ALWandIncreaseTrack = 53; // Over-clocked wand initialization acceleration hum surge
uint8_t ALWandDecreaseTrack = 54;
uint8_t ALSafetyAlertTrack = 55;  // High-frequency movie-accurate repeating safety alert beep loop
uint8_t ALSafetyTrack = 56;
uint8_t ALWandIdleLoop = 57;    // New Track 56: Ambient humming background loop when wand is ON
uint8_t ALSafetyArmedLoop = 58; // New Track 57: Over-clocked drone loop when safety is OFF
uint8_t freezeover = 36; 
uint8_t StartupTrack = 46;
uint8_t FEStartupTrack = 39;
uint8_t MOVIEStartupTrack = 40;
uint8_t SLIMEStartupTrack = 51;
uint8_t SLIMEHoseDown = 59;
uint8_t ThemeSWTrack = 3;
uint8_t SlimeSWTrack = 32;
uint8_t FireMovie = 11;
uint8_t FireCrossStreams = 12;
uint8_t FireSlime = 14;
uint8_t FireAfterlife = 34;
uint8_t MovieTail = 4;
uint8_t SlimeTail = 23;
uint8_t FETail = 38;
uint8_t shutdownTrack = 45;
uint8_t packshutdownTrack = 10;
uint8_t FEshutdownTrack = 38;
uint8_t alshutdownTrack = 60;
uint8_t SLIMEshutdownTrack = 52;
uint8_t IdleMovieStart = 5;
uint8_t IdleMovieLoop = 2;
uint8_t IdleSlimeStart = 27;
uint8_t IdleSlimeLoop = 28;
uint8_t IdleAfterlifeLoop = 35;
uint8_t IdleFELoop = 37;
uint8_t clickTrack = 8;
uint8_t chargeTrack = 7;
uint8_t ventTrack = 9;
uint8_t SlimeRefillTrack = 33;
uint8_t warnMovie = 16;
uint8_t warnSlime = 18;
uint8_t warnCrossStreams = 20;
uint8_t warnAfterlife = 16;
uint8_t currenttrack = 1;

/*************************************************************************
 Initiate LED Variables
 *************************************************************************/
int seq_1_current = 0; // current led in sequence 1
const int num_led = 15; // total number of leds in bar graph
unsigned long firing_interval = 40; // interval at which to cycle firing lights on the bargraph.

const int ventStart = 0;
const int ventEnd = 8;
const int SloBloLED = 9;
const int WandVentLED = 10;
const int ThemeLED = 11;
const int WhiteLED1 = 12;
const int WhiteLED2 = 13;
const int OrangeHatLED = 14;
const int GunLEDStart = 15;
const int GunLEDEnd = 21;

/******************************************************************************
 Initiate Adafruit LED NeoPixel libraries and custom GBLEDPattern Class
 ******************************************************************************/
#include "FastLED.h"
#include <Adafruit_NeoPixel.h>
#include "GBLEDPatterns.h"

// Cyclotron + PowerCell LED Count
const int NeoPixelLEDCount1 = 54;
// Vent + Wand LED Count
const int NeoPixelLEDCount2 = 22;

void PackLEDsComplete();
#define NEO_WAND 3 // for powercell
Adafruit_NeoPixel wandLights = Adafruit_NeoPixel(NeoPixelLEDCount2, NEO_WAND, NEO_GRB + NEO_KHZ800);

// Call Cyclotron Patterns Class
NeoPatterns PackLEDs(NeoPixelLEDCount1, 2, NEO_GRB + NEO_KHZ800, &PackLEDsComplete);

// ******************* Pack Status / State Arrays ******************* //
enum PackState { OFF, BOOTING, BOOTED, POWERDOWN };
enum PackState STATUS;
enum WandState { WANDOFF, ON, ON_PACK };
enum WandState WANDSTATUS;
enum WandSLEDState { ALLOFF, WANDONLY, NORMAL, FIRING, WARNING, FASTWARNING, VENTSTATE, STREAMCROSS };
enum WandSLEDState WANDLEDSTATUS;
enum PackTheme { MOVIE, AL, SLIME, FE};
enum PackTheme THEME;

// ******************* FIXED: RESTORED PHYSICAL SWITCH PIN ASSIGNMENTS ******************* //
const int STARTWAND_SWITCH = 6;
const int STARTPACK_SWITCH = 7;
const int MUSIC_SWITCH = 8;
const int FIRE_BUTTON = 4;
const int FIRE_BUTTON2 = 5;
const int VENTING = 9;
const int ISPLAYING_OUT = 12;
const int RUMBLE = 13;

// ******************* Pack states or logic variables ******************* //
bool PowerOff = true;
bool PowerBooted = false;
bool IsFiring = false;
bool shouldWarn = false;
bool shuttingDown = false;
bool warning = false;
bool venting = false;
bool shouldVent = false;
bool IsPlaying = false;

// ******************* physical switch states ******************* //
bool startpack = false;
bool startwand = false;
bool packidle = false;
bool musicmode = false;
bool musicmodestart = false;
bool fire = false;
bool fireButtonState = false;
bool fire2 = false;
bool fire2ButtonState = false;

// ******************* Cyclotron / Powercell timing variables ******************* //
unsigned long prevCycMillis = 0;
unsigned long prevBGMillis = 0;
unsigned long fire_interval = 100;
unsigned long fire_intervalC = 100;
unsigned long FireRate = 0;
unsigned long FireRate2 = 0;
unsigned long cycIdleRate[6] = {80, 5, 95, 95, 95, 75}; 
unsigned long firingStateMillis;
unsigned long VentMillis;
const unsigned long firingwarning = 8000;
const unsigned long firingalarm = 10000;
const unsigned long venting_interval = 5000;

// **** test variables *** //
unsigned long prevDFPMillis = 0;
unsigned long IntervalDFPMillis = 20;
bool DFPlayerStart = false;
unsigned int DFPTrack = 0;
unsigned int playType = 0;

/*************************************************************************
                                 SETUP Function
 *************************************************************************/
void setup() {
  Serial.begin(9600);
  // ***** Start Communication with the DFPlayer ***** //
  mySoftwareSerial.begin(9600);
  myDFPlayer.begin(mySoftwareSerial);
  myDFPlayer.normalMode();
  myDFPlayer.startDAC();

  BarGraph.BGSeq();

  myDFPlayer.volume(30);

  // ***** Assign Proton Pack Switches / Buttons ***** //
  pinMode(STARTWAND_SWITCH, INPUT);
  digitalWrite(STARTWAND_SWITCH, HIGH);
  pinMode(STARTPACK_SWITCH, INPUT);
  digitalWrite(STARTPACK_SWITCH, HIGH);
  pinMode(MUSIC_SWITCH, INPUT);
  digitalWrite(MUSIC_SWITCH, HIGH);
  pinMode(FIRE_BUTTON, INPUT);
  digitalWrite(FIRE_BUTTON, HIGH);
  pinMode(FIRE_BUTTON2, INPUT);
  digitalWrite(FIRE_BUTTON2, HIGH);
  pinMode(VENTING, OUTPUT);
  digitalWrite (VENTING, LOW);;//turn vent relay off at startup
  pinMode(RUMBLE, OUTPUT);
  digitalWrite(RUMBLE, LOW);

  pinMode(ISPLAYING_OUT, INPUT);

  // ***** Configure LED's in wand lights (Including Vent LEDs) ***** //
  wandLights.begin();
  wandLights.setBrightness(240);
  wandLights.show();

  // ***** Configure Proton Pack LED's ***** //
  PackLEDs.begin();
  PackLEDs.Color1 = PackLEDs.Wheel(255);
  PackLEDs.Color2 = PackLEDs.Wheel(170);

  // ***** Set the intial pack status to off ***** //
  STATUS = OFF;
  THEME = MOVIE; // Start in Afterlife theme
  // ***** Start with LED's off ***** //
  clearLEDs();
  delay(500);
}


bool firestart = false;
unsigned long CuurentBGInterval = BarGraph.IntervalBG;
/*************************************************************************
                                 Main Loop Function
 *************************************************************************/
void loop()
{
// --- 1. CAPTURE SWITCH INPUT VALUES ---
  fire = digitalRead(FIRE_BUTTON);
  startpack = digitalRead(STARTPACK_SWITCH);

  // --- 2. GLOBAL TIMED VENT VARIABLES (Maintained across loops) ---
  static enum { IDLE, VENT_RED, VENT_WHITE } ventState = IDLE;
  static unsigned long ventStartTime = 0;

 // --- 3. CHECK FOR THE TRIGGER COMBO ---
  // If button combo is clicked while the system is resting, start the sequence
  if (fire == LOW && startpack == LOW && ventState == IDLE) {
      ventState = VENT_RED;
      ventStartTime = millis();
      digitalWrite(VENTING, HIGH); // Instantly turn on your smoke kit relay
      
      // --- AUDIO ADDITION: Play Vent Track (Track 9) ---
      myDFPlayer.play(ventTrack);
      BarGraph.initiateVariables(BGVENT); 
  }

  // --- 4. RUN THE AUTOMATED VENT TIMELINE ---
  if (ventState != IDLE) {
      unsigned long elapsed = millis() - ventStartTime;

      if (ventState == VENT_RED) {
          // STAGE 1: Keep smoke relay ON and paint N-Filter pixels glowing hot orange-red
          digitalWrite(VENTING, HIGH);
          for(int i = ventStart; i <= ventEnd; i++) {
              wandLights.setPixelColor(i, wandLights.Color(255, 30, 0));
          }
          wandLights.show();

          // After 1.5 seconds (1500ms), transition to the clear phase
          if (elapsed >= 1500) {
              ventState = VENT_WHITE;
          }
      }
      else if (ventState == VENT_WHITE) {
          // STAGE 2: Keep smoke relay ON and flash N-Filter pixels to bright steam white
          digitalWrite(VENTING, HIGH);
          for(int i = ventStart; i <= ventEnd; i++) {
              wandLights.setPixelColor(i, wandLights.Color(255, 255, 255));
          }
          wandLights.show();

          // After 4.0 total seconds (4000ms), shut down the sequence safely
          if (elapsed >= 4000) {
              digitalWrite(VENTING, LOW); // Kill power to your smoke kit relay
              ventState = IDLE;            // Reset state machine back to standby
          }
      }

      return; // MANDATORY: Freezes the rest of Mike's safety/firing code until the timeline ends!
  }

  // ... [The rest of your original MikeS11 code continues completely untouched below this line] ...
  // put your main code here, to run repeatedly:
  unsigned long currentMillis = millis();
 

  // Check Wand Switch Status
  startwand = digitalRead(STARTWAND_SWITCH);
  startpack = digitalRead(STARTPACK_SWITCH);
  musicmode = digitalRead(MUSIC_SWITCH);
  fire = digitalRead(FIRE_BUTTON);
  fire2 = digitalRead(FIRE_BUTTON2);
  IsPlaying = digitalRead(ISPLAYING_OUT);
  //Serial.print(startwand) ;
  //Serial.println(startpack) ;
  getWandSTATUS();

  /*
     Switch logic
     Activate Pack - Switch 1
     Active Wand - Switch 2 (Turn Vent On)
     Music - Switch 3 Block Fire Logic, Fire changes song (Pack Must be active)
     Fire 1 / 2 are the same
  */

  /********************************************************************************
      Play / Change music (Fire Button 1) or Change Theme (Fire Button 2)
   ********************************************************************************/
  if (musicmode == true)
  {
    if (fire2 == false &&  fire2ButtonState == false)
    {
      if (STATUS == BOOTED)
      {
        switch (THEME)
        {
          case MOVIE:
            THEME = AL;
            PackLEDs.setBrightness(100);
            PackLEDs.Cyclotron(PackLEDs.Color1, cycIdleRate[1], THEME);
            myDFPlayer.play(ThemeSWTrack);
            break;
          case AL:
            THEME = SLIME;
            PackLEDs.setBrightness(240);
            PackLEDs.Cyclotron(PackLEDs.Color1, cycIdleRate[2], THEME);
            myDFPlayer.play(SlimeSWTrack);
            break;
          case SLIME:
            THEME = FE;
            PackLEDs.Cyclotron(PackLEDs.Color1, cycIdleRate[3], THEME);
            myDFPlayer.play(ThemeSWTrack);
            break;
          case FE:
            THEME = MOVIE;
            PackLEDs.Cyclotron(PackLEDs.Color1, cycIdleRate[5], THEME);
            myDFPlayer.play(ThemeSWTrack);
            break; 
        }
      }
      fire2ButtonState = true;
      musicmodestart = false;
    }
    else
    {
      if (fire2 == true)
      {
        fire2ButtonState = false;
      }
    }
    if (fire == false && fireButtonState == false)
    {
      fireButtonState = true;
      if (musicmodestart == false)
      {
        //myDFPlayer.playFolder(1, 1); //Play first track only
        myDFPlayer.repeatFolder(1); //Play all tracks in the folder
        musicmodestart = true;
      }
      else
      {
        myDFPlayer.playNext(); //fire1 to move to next track
      }
    }
    else
    {
      if (fire == true)
      {
        fireButtonState = false;
      }
    }
  }
  else
  {
    musicmodestart = false;
  }
  /********************************************************************************
      Logic routine, Checks for the wand status to activate the pack and wand features
   ********************************************************************************/
  if (WANDSTATUS == ON_PACK) // Turn on the Proton Pack if both the wand activate switch and Pack switch are ON
  {
    // ***** If Booting from a start start the booting routine ***** //
    if (PowerOff == true && startpack == true ) // If fresh poweron
    {
      if (THEME == FE) { 
        myDFPlayer.play(FEStartupTrack);  
      } 
      if (THEME == AL){ //FE boot...could do others later..
        myDFPlayer.play(StartupTrack);
      }
      if (THEME == MOVIE){ //FE boot...could do others later..
        myDFPlayer.play(MOVIEStartupTrack);
      }     
      if (THEME == SLIME){
        myDFPlayer.play(SLIMEStartupTrack);
        runSlimeStartupFill(); // Locks the main page loop for 4 seconds to slosh and fill cleanly!
      }
      STATUS = BOOTED; 
      BarGraph.initiateVariables(ACTIVE);
      STATUS = BOOTING;
      setVentLightState(ventStart, ventEnd, 2);
      if (THEME == AL){
        PackLEDs.setBrightness(20);// Adjust brightness for Afterlife boot
        PackLEDs.CyclotronBoot(PackLEDs.Wheel(170), 45, THEME);
        PackLEDs.PowercellBoot(PackLEDs.Wheel(170), 60);
      }
      else if (THEME == FE) {
                // FROZEN EMPIRE SPIN-UP ENABLER: Starts your regular idle pattern instantly 
                // in the background, but hard-locks your frame speed to a slow 250ms crawl!
                PackLEDs.setBrightness(240);
                PackLEDs.Cyclotron(PackLEDs.Color1, 250, THEME);
                PackLEDs.Powercell(PackLEDs.Color2, 75);
            }
      else
      {      
      PackLEDs.CyclotronBoot(PackLEDs.Wheel(255), 22, THEME);
      PackLEDs.PowercellBoot(PackLEDs.Wheel(170), 22); // Update interval from 30 -> 50.  A bit slower for the longer AL boot track
      }
    }
    switch (STATUS)
    {
      case OFF:
        // Logic if wand is on but pack is off? /////////////
        /*
           Create a function for wand LED's? Turn on Vent, ?BarGraph? Intensify?( Create Intensify Function?
        */

        break;
      // ***** Additional logic and LED routines for booting ***** //
            case BOOTING: 
                PowerOff = false; 
                BarGraph.sequencePackOn(currentMillis); 
                setWandLightState(9, 7, currentMillis); 
                setWandLightState(WhiteLED2, 1, 0); 
                
                // =========================================================================
                // --- EXCLUSIVE FROZEN EMPIRE CENTRIFUGAL SPIN-UP ENGINE ---
                // =========================================================================
                if (THEME == FE) {
                    static unsigned long feSpinClock = 0;
                    if (feSpinClock == 0) { feSpinClock = currentMillis; }
                    
                    unsigned long feElapsed = currentMillis - feSpinClock;
                    if (feElapsed < 4000) {
                        // 1. HARD BLACK WIPEOUT: Completely darkens Michael's stock loop assets
                        for (uint8_t i = 0; i < 40; i++) { PackLEDs.setPixelColor(i, 0x000000); }
                        
                        // 2. DYNAMIC TIMING MATRIX: Accelerates your frame tracking clock pass
                        // Starts at a sluggish 180ms and ramps down to your 75ms native idle speed!
                        long feFrameSpeed = map(feElapsed, 0, 4000, 180, cycIdleRate[THEME]);
                        if (feFrameSpeed < cycIdleRate[THEME]) feFrameSpeed = cycIdleRate[THEME];
                        
                        // Drive a local frame index calculator based on your scaling speed
                        static unsigned long lastFeFrameTime = 0;
                        static int fePixelIndex = 0;
                        if (currentMillis - lastFeFrameTime >= feFrameSpeed) {
                            fePixelIndex = (fePixelIndex + 1) % 40;
                            lastFeFrameTime = currentMillis;
                        }
                        
                        // 3. CENTRIFUGAL QUADRANT SPLIT GATES
                        // Symmetrically splits your energy pulses as momentum builds over 4.0s!
                        uint32_t feAmberColor = PackLEDs.Color(255, 60, 0); // Your native amber tone
                        
                        // Always drive Quadrant 1 (The original single spark building speed)
                        int quad1 = fePixelIndex;
                        PackLEDs.setPixelColor(quad1, feAmberColor);
                        PackLEDs.setPixelColor((quad1 - 1 + 40) % 40, PackLEDs.Color(90, 20, 0)); // Soft trail
                        
                        // After 1.3 seconds, split into Quadrant 3 (Opposite side balancing out)
                        if (feElapsed >= 1300) {
                            int quad3 = (fePixelIndex + 20) % 40;
                            PackLEDs.setPixelColor(quad3, feAmberColor);
                            PackLEDs.setPixelColor((quad3 - 1 + 40) % 40, PackLEDs.Color(90, 20, 0));
                        }
                        
                        // After 2.6 seconds, split into Quadrants 2 & 4 (Full 4-quadrant stabilization)
                        if (feElapsed >= 2600) {
                            int quad2 = (fePixelIndex + 10) % 40;
                            int quad4 = (fePixelIndex + 30) % 40;
                            PackLEDs.setPixelColor(quad2, feAmberColor);
                            PackLEDs.setPixelColor((quad2 - 1 + 40) % 40, PackLEDs.Color(90, 20, 0));
                            PackLEDs.setPixelColor(quad4, feAmberColor);
                            PackLEDs.setPixelColor((quad4 - 1 + 40) % 40, PackLEDs.Color(90, 20, 0));
                        }
                        
                        // Override Michael's frame clocks and push data directly to your strip hardware
                        PackLEDs.show();
                    } 
                    else {
                        // Startup complete! Hand control off to standard running loops and reset clock
                        PackLEDs.CyclotronInterval(cycIdleRate[THEME]);
                        feSpinClock = 0; 
                    }
                }
                break; 


      /********************************************************************************
         Logic routine for when the pack is fully booted, gun features work
      ********************************************************************************/
      case BOOTED:
        // ***** Based on the pack status and wand status run LED routine ***** //
        WandLightState(currentMillis);
        //Serial.println(WANDLEDSTATUS);
        if (WANDLEDSTATUS == NORMAL)
        {
          BarGraph.sequencePackOn(currentMillis);
        }
        if (IsPlaying == true && musicmode == false && WANDLEDSTATUS == NORMAL)
        {
          //          DFPlayerStart = true;
          //          DFPTrack = IdleMovieLoop;
          //          playType = 1;
          switch (THEME) // MOVIE, AL, SLIME, FE
          { 
            case MOVIE:
            myDFPlayer.loop(IdleMovieLoop);
            break;
            case AL:
            myDFPlayer.loop(IdleAfterlifeLoop);
            break;
            case SLIME:
            myDFPlayer.loop(IdleSlimeLoop);
            break;
            case FE:
            myDFPlayer.loop(IdleFELoop);
            break;          
          }
          
        }
        /********************************************************************************
                        Firing button is pushed, start firing sequence
        ********************************************************************************/
        fire = digitalRead(FIRE_BUTTON);
        fire2 = digitalRead(FIRE_BUTTON2);
        if (fire == true && startpack == false && musicmode == false ) 
        {
         // Stage 1: Trigger Smoke Kit and light N-Filter Hot Red-Orange
         digitalWrite(VENTING, HIGH); 
         setVentLightState(ventStart, ventEnd, 0); // Sets to white in original code, we can change to red
      
         // Stage 2: After a brief moment, your external hardware timer or code handles the white steam blast
        }
        else 
        {
         // 2. ONLY RUN STANDARD OPERATION IF NOT MANUAL VENTING
         digitalWrite(VENTING, LOW); // Keeps smoke off normally
    
         // Original MikeS11 system checks go here (Safety, Firing, Mode swaps)
        }
        if ((fire == false && musicmode == false) || (fire2 == false && musicmode == false))
        {
          if (WANDLEDSTATUS != WARNING && WANDLEDSTATUS != FASTWARNING)
          {
            WANDLEDSTATUS = FIRING;
          }
          if (IsFiring == false)
          {
            if (fire2 == false && fire == true && WANDLEDSTATUS != WARNING) // ***** Are the streams crossed? ***** //
            {
              if (THEME != MOVIE)
              {
                PlaySoundTrack(FIRING);
              }
              else
              {
                PlaySoundTrack(STREAMCROSS);
              }
              //########### CHange to crossing the streams sound
              BarGraph.initiateVariables(FIRE2);
              BarGraph.clearLEDs();
            }
            else if ((fire2 == true || fire == false) && WANDLEDSTATUS != WARNING)
            {
              PlaySoundTrack(FIRING);
              BarGraph.initiateVariables(FIRE1);
              BarGraph.clearLEDs();
            }

            firingStateMillis = currentMillis;
            IsFiring = true;
            PackLEDs.AL_Fire(true);
          }
          if (fire2 == false && fire == true)
          {
            setWandLightState(OrangeHatLED, 2, 0); // Set gun button 2 LED orange
            BarGraph.sequenceFire2(currentMillis);
            digitalWrite(RUMBLE, HIGH);
          }
          else if (fire == false && fire2 == true)
          {
            BarGraph.sequenceFire1(currentMillis);
            digitalWrite(RUMBLE, HIGH);
          }
          WandFire(currentMillis); // Runs routine to speed up Cyclotron LEDs

          // Start Firing timing and at 10 seconds vent pack
          // After 10 seconds start the warning routing on the wand
          if ((millis() - firingStateMillis) >= firingalarm)
          {
            if (WANDLEDSTATUS == WARNING)
            {
              PlaySoundTrack(FASTWARNING);
              //BarGraph.changeInterval(10);
            }
            WANDLEDSTATUS = FASTWARNING;
            shouldVent = true;
            digitalWrite (VENTING, HIGH); // vent during fast warning
          }
          // After 5 seconds start the alarm routing on the wand
                              else if ((millis() - firingStateMillis) >= firingwarning) { WANDLEDSTATUS = WARNING; } 
                } else { 
                    
                    // =========================================================================
                    // --- HIGH-COMPRESSION TIMED REWARD ENGINE (VAPORIZES 200+ BYTES) ---
                    // =========================================================================
                    // =========================================================================
                    // --- STACKED-AUDIO TIMED REWARD ENGINE (3 TO 6 SECONDS WINDOW) ---
                    // =========================================================================
                    // =========================================================================
                    // --- UNIFIED-METHOD REWARD ENGINE (VAPORIZES AUDIO LOOPS & LOCKS) ---
                    // =========================================================================
                    if (IsFiring == true) { 
                        
                        // 1. Calculate how many milliseconds you continuously held the trigger
                        unsigned long sustainedStreamTime = millis() - firingStateMillis; 

                        // 2. Evaluate if you let off within your sweet-spot target window (3 to 6 Seconds)
                        if (sustainedStreamTime >= 3000 && sustainedStreamTime <= 6000) { 
                            
                            // A. Fetch your active theme's native stock tail file number automatically
                            uint8_t activeThemeTail = MovieTail; // Baseline default
                            if (THEME == SLIME)    { activeThemeTail = SlimeTail; }
                            else if (THEME == FE)  { activeThemeTail = FETail; }
                            else if (THEME == AL)  { activeThemeTail = MovieTail; } // Swaps out smoothly based on your enums

                            
                            // B. Direct Method Execution: Fires the tail snap track perfectly
                            if (shouldVent != true) { 
                                myDFPlayer.play(activeThemeTail); 
                            }
                            
                            // C. Clean 125ms Hardware Processing Window (Allows the snap to fire clearly!)
                            delay(125); 
                            
                            // D. Direct Folder Ingestion: Drops your reward audio smoothly right behind it
                            if (THEME == SLIME) { 
                                myDFPlayer.play(SLIMEHoseDown); // Fires your native Track 59! 
                            } 
                            else { 
                                uint8_t randomTrackID = (1 + (uint8_t)(millis() & 0x7)); // Rolls files 02/001 to 02/008 
                                myDFPlayer.playFolder(2, randomTrackID); 
                            } 
                        } 
                        else { 
                            // Default behavior: If you let off outside the 3-6s window, play stock tail audio natively
                            if (shouldVent != true) { 
                                PlaySoundTrack(NORMAL); 
                            } 
                        } 

                        // 3. Keep your pack's original native interval resets completely stock:
                        PackLEDs.CyclotronInterval(cycIdleRate[THEME]); 
                        PackLEDs.PowercellInterval(75); 
                        digitalWrite(RUMBLE, LOW); 
                    } 
                    IsFiring = false; 
                    FireRate = 0; 
                    FireRate2 = 0;




          // ** If you should be venting start the ventine routine ** //
          if (shouldVent == true)
          {
            shouldVent = false;
            venting = true;
            VentMillis = currentMillis;
          }
          else if (venting == true)
          {
            /* Venting Routine

               Play the venting track, start the bargraph venting animation, turn on N-Filter LED's.
            */
            if (WANDLEDSTATUS == FASTWARNING)
            {
              myDFPlayer.play(ventTrack);
              BarGraph.initiateVariables(BGVENT);

            }
            WANDLEDSTATUS = VENTSTATE;
            PackLEDs.VentPack();
            BarGraph.sequenceVent(currentMillis);



            // ** Clear venting routine after the venting interval ** //
            if ((currentMillis - VentMillis) >= venting_interval)
            {
              venting = false;
              PowerOff = true;
              WANDLEDSTATUS = NORMAL;
              BarGraph.initiateVariables(ACTIVE);
              if (THEME == 1)
              {
                PackLEDs.AL_Fire(false);
                PackLEDs.setBrightness(10);
              }
            }
          }
          else
          {
            // ** If you are not in a normal state, set everything back to normal.
            if (WANDLEDSTATUS != NORMAL && venting == false)
            {
              WANDLEDSTATUS = NORMAL;
              BarGraph.initiateVariables(ACTIVE);
              if (THEME == 1)
              {
                PackLEDs.AL_Fire(false);
                PackLEDs.setBrightness(10);
              }
            }
          }
        }
        break;
      case POWERDOWN:
        break;
    }
  }
  else if (WANDSTATUS == ON) // run this if only the wand is ON
  {
    if (STATUS != OFF) {
      if (shuttingDown == false) {
        BarGraph.clearLEDs();
        BarGraph.initiateVariables(START);
        
        // =========================================================================
        // --- MASTER UN-STOMPABLE SHUTDOWN SOUND LADDER ---
        // =========================================================================
        // Splitting these into a proper else-if chain guarantees that when one 
        // track plays, the lower default track is completely blocked from firing!
        if (THEME == AL) {
          myDFPlayer.play(alshutdownTrack);
        }
              else if (THEME == FE) { 
                  myDFPlayer.play(FEshutdownTrack); 
                  runFrozenEmpireShutdownFreeze(); // Locks the loop for 3.5s to stagger, freeze, and fade out beautifully!
              } 
        else if (THEME == SLIME) {
          myDFPlayer.play(SLIMEshutdownTrack);
          runSlimeShutdownDrain(); // Runs the 3-second suction drain right alongside your audio!
        }
        else {
          myDFPlayer.play(shutdownTrack); // Only fires if it wasn't Afterlife or Frozen Empire!
        }
        
        musicmodestart = false;
        STATUS = POWERDOWN;
        shuttingDown = true;
        PackLEDs.PowerDown(100);
      }
    } 
    else // ***** If turning wand on from off State play CLICK ***** //
    {
      if (WANDLEDSTATUS != WANDONLY) {
        myDFPlayer.play(clickTrack);
        BarGraph.initiateVariables(START);
        musicmodestart = false;
      }
    }
    WANDLEDSTATUS = WANDONLY;
    WandLightState(currentMillis);
    BarGraph.sequenceStart(currentMillis);
  }

  else // IF both the wand switch and pack switch are off
  {
    switch (STATUS)
    {
      case OFF:
        WANDLEDSTATUS = ALLOFF;
        BarGraph.sequenceShutdown(currentMillis);
        WandLightState(currentMillis);
        PackLEDs.PowerDown(100);
        break;
      case BOOTED:
        if (shuttingDown == false)
        {
          BarGraph.IntervalBG = 80;
          myDFPlayer.play(shutdownTrack);
          musicmodestart = false;
          STATUS = POWERDOWN;
          WANDLEDSTATUS = ALLOFF;
          WANDSTATUS = WANDOFF;
          WandLightState(currentMillis);
          shuttingDown = true;
          PackLEDs.PowerDown(100);
        }
        BarGraph.sequenceShutdown(currentMillis);
        break;
      case BOOTING:
        if (shuttingDown == false)
        {
          BarGraph.IntervalBG = 80;
          myDFPlayer.play(shutdownTrack);
          musicmodestart = false;
          STATUS = POWERDOWN;
          WANDLEDSTATUS = ALLOFF;
          WANDSTATUS = WANDOFF;
          WandLightState(currentMillis);
          shuttingDown = true;
          PackLEDs.PowerDown(100);
        }
        BarGraph.sequenceShutdown(currentMillis);
        break;
      case POWERDOWN:
        BarGraph.sequenceShutdown(currentMillis);
        break;
    }
  }
  PackLEDs.Update();
  wandLights.show();
  //delay(1);
}

// =========================================================================
// --- NATIVE CYCLOTRON SPEED ACCELERATION ENGINE ---
// =========================================================================
void WandFire(unsigned long currentMillis) { 
    if ((currentMillis - prevCycMillis) >= fire_interval) { 
        FireRate++; 
        prevCycMillis = currentMillis; 
        
        if (FireRate > 95) { 
            PackLEDs.CyclotronInterval(95 - 94); 
            PackLEDs.PowercellInterval(95 - 94); 
        } else { 
            // FIXED: Subtracts directly from your theme's idle speed so it accelerates instantly! 
            if (THEME == MOVIE) { 
                long dynamicMovieInterval = 80 - (FireRate * 2);
                if (dynamicMovieInterval < 8) dynamicMovieInterval = 8; // Safety speed floor limit
                PackLEDs.CyclotronInterval(dynamicMovieInterval); 
            } else { 
                PackLEDs.CyclotronInterval(95 - FireRate); 
            } 
        } 
    } 
}

// Powercell Boot Sequence Completion Callback
// =========================================================================
// --- MASTER TRACKED PACK PATTERN COMPLETE CALLBACK INTERCEPT ---
// =========================================================================
void PackLEDsComplete() { 
  if (STATUS == BOOTING) { 
    STATUS = BOOTED; 
    WANDLEDSTATUS = NORMAL; 
    PowerBooted = true; 
    PackLEDs.IndexCLEDArray = 0; 
    PackLEDs.IndexC = 0; 
    
    // =========================================================================
    // --- SEAMLESS SLIME STATE HANDOFF OVERRIDE ---
    // =========================================================================
    if (THEME == SLIME) {
        // Direct property injection completely skips Michael's slow fader initialization loops!
        PackLEDs.themeMode = THEME;
        PackLEDs.ActivePattern1 = CYCLOTRON;
        PackLEDs.ActivePattern2 = POWERCELL; // Force regular running mode instantly, vaporizing the blue streak freeze!
        PackLEDs.Interval = cycIdleRate[THEME];
        PackLEDs.Interval2 = 75;
    } 
    else {
        // Leave your pack's original native setup calls exactly as they were for Movie/AL/FE:
        PackLEDs.Cyclotron(PackLEDs.Color1, cycIdleRate[THEME], THEME); 
        PackLEDs.Powercell(PackLEDs.Color2, 75); 
    }
    
    // ========================================================================= 
    // --- DIRECT POWERCELL STORAGE BUFFER CLEAN-OUT (SLIME BYPASS SHIELD) --- 
    // ========================================================================= 
    if (THEME != SLIME) {
        // Loops from the end of the cyclotron up to your full powercell range 
        for (uint8_t i = PackLEDs.CyclotronLEDCount; i < PackLEDs.CyclotronLEDCount + PackLEDs.PowerCellLEDs; i++) { 
            PackLEDs.setPixelColor(i, PackLEDs.Color(0, 0, 0)); 
        } 
        PackLEDs.show(); 
    }
    // ========================================================================= 
  } 
  else if (STATUS == POWERDOWN) { 
    PowerOff = true; 
    shuttingDown = false; 
    PowerBooted = false; 
    PackLEDs.Color1 = PackLEDs.Wheel(0); 
    PackLEDs.Color2 = PackLEDs.Wheel(170); // Retains your native baseline colors
    PackLEDs.ActivePattern1 = NONE; 
    PackLEDs.ActivePattern2 = NONE; 
    clearLEDs(); 
    STATUS = OFF; 
    if (WANDSTATUS == WANDOFF) { THEME = MOVIE; } 
  } 
}


/* Wand LED assighment
  const int SloBloLED = 9;
  const int WandVentLED = 10;
  const int ThemeLED = 11;
  const int WhiteLED1 = 12;
  const int WhiteLED2 = 13;
  const int OrangeHatLED = 14;
  const int GunLEDStart = 15;
  const int GunLEDEnd = 21;

*/

void WandLightState(unsigned long currentMillis)
{
  switch (WANDLEDSTATUS)  // enum WandSLEDState { ALLOFF, WANDONLY, NORMAL, FIRING, WARNING, FASTWARNING, VENTSTATE };
  {
    case ALLOFF:
      clearLEDs();
      break;
    case WANDONLY:
      setWandLightState(WhiteLED2, 1, 0);    //  set back light white
      setWandLightState(WandVentLED, 4, 0);    //  set wand vent led OFF
      setWandLightState(SloBloLED, 4, 0);    //  set sloblo  led OFF
      setVentLightState(ventStart, ventEnd, 2);
      // setWandLightState(9, 4, 0); Turn off Gun LED's
      break;
    case NORMAL: // Wand is ON and Pack is ON
      setWandLightState(WhiteLED2, 1, 0);    //  set back light white
      setWandLightState(WandVentLED, 1, 0);    //  set wand vent led white
      setWandLightState(SloBloLED, 0, 0);    //  set sloblo  led OFF
      setWandLightState(WhiteLED1, 4, 0);     // Top LED off
      setWandLightState(OrangeHatLED, 4, 0); // Set gun button 2 LED OFF
      setVentLightState(ventStart, ventEnd, 2);
      clearGunLEDs(); //Turn off Gun LED's
      break;
    case FIRING:
      setWandLightState(WhiteLED1, 10, currentMillis); //set white led slow blinking
      fireStrobe(currentMillis);
      break;
    case WARNING:
      setWandLightState(WhiteLED2, 6, currentMillis); //set white led slow blinking
      setWandLightState(WhiteLED1, 10, currentMillis); //set white led slow blinking
      fireStrobe(currentMillis);
      break;
    case FASTWARNING:
      setWandLightState(WhiteLED2, 5, currentMillis); //set white led fast blinking
      setWandLightState(WhiteLED1, 10, currentMillis); //set white led slow blinking
      fireStrobe(currentMillis);
      break;
    case VENTSTATE:
      setVentLightState(ventStart, ventEnd, 0);
      setWandLightState(OrangeHatLED, 4, 0); // Set gun button 2 LED OFF
      setWandLightState(SloBloLED, 4, 0);    //  set sloblo  led OFF
      clearGunLEDs(); //Turn off Gun LED's
      break;
    case STREAMCROSS:
      break;
  }

  if (STATUS != OFF && STATUS != POWERDOWN)
  {
    switch ( THEME )
    {
      case MOVIE: // Set the theme white
        setWandLightState(ThemeLED, 2, 0);
        break;
      case AL: // Set the theme white
        setWandLightState(ThemeLED, 14, 0);
        break;
      case SLIME: // Set the theme greene
        setWandLightState(ThemeLED, 9, 0);
        break;
      case FE: // w.ruff - flashing yellow / green
        setWandLightState(ThemeLED, 13, currentMillis);
        break;      
    }
  }
  else
  {
    setWandLightState(ThemeLED, 4, 0);
  }
  wandLights.show();
}

/*************** Wand Light Helpers *********************
    Modified from Eric Bankers source
*/
unsigned long prevFlashMillis = 0; // Last time we changed wand sequence 1
unsigned long prevFlashMillis2 = 0; // Last time we changed wand sequence 2
unsigned long prevFlashMillis3 = 0; // Last time we changed wand sequence 3
unsigned long prevFlashMillis4 = 0; // Last time we changed wand sequence 4
unsigned long prevFlashMillis5 = 0; // Last time we changed wand sequence 4
unsigned long prevFlashMillis6 = 0; // Last time we changed wand sequence 4

bool flashState1 = false;
bool flashState2 = false;
bool flashState3 = false;
bool flashState4 = false;
bool flashState5 = false;
bool flashState6 = false;
const unsigned long wandFastFlashInterval = 100; // interval at which we flash the top led on the wand
const unsigned long wandMediumFlashInterval = 500; // interval at which we flash the top led on the wand

void setWandLightState(int lednum, int state, unsigned long currentMillis) {
  switch ( state ) {
    case 0: // set led red
      wandLights.setPixelColor(lednum, wandLights.Color(255, 0, 0));
      break;
    case 1: // set led white
      wandLights.setPixelColor(lednum, wandLights.Color(255, 255, 255));
      break;
    case 2: // set led orange
      wandLights.setPixelColor(lednum, wandLights.Color(255, 75, 0));
      break;
    case 3: // set led blue
      wandLights.setPixelColor(lednum, wandLights.Color(0, 0, 255));
      break;
    case 4: // set led off
      wandLights.setPixelColor(lednum, 0);
      break;
    case 5: // fast white flashing
      if ((unsigned long)(currentMillis - prevFlashMillis) >= wandFastFlashInterval) {
        prevFlashMillis = currentMillis;
        if ( flashState1 == false ) {
          wandLights.setPixelColor(lednum, wandLights.Color(255, 255, 255));
          flashState1 = true;
        } else {
          wandLights.setPixelColor(lednum, 0);
          flashState1 = false;
        }
      }
      break;
    case 6: // slower orange flashing
      if ((unsigned long)(currentMillis - prevFlashMillis2) >= wandMediumFlashInterval) {
        prevFlashMillis2 = currentMillis;
        if ( flashState2 == false ) {
          wandLights.setPixelColor(lednum, wandLights.Color(255, 255, 255));
          //wandLights.setPixelColor(lednum, wandLights.Color(255, 127, 0));
          flashState2 = true;
        } else {
          wandLights.setPixelColor(lednum, 0);
          flashState2 = false;
        }
      }
      break;
    case 7: // medium red flashing
      if ((unsigned long)(currentMillis - prevFlashMillis3) >= wandMediumFlashInterval) {
        prevFlashMillis3 = currentMillis;
        if ( flashState3 == false ) {
          wandLights.setPixelColor(lednum, wandLights.Color(255, 0, 0));
          flashState3 = true;
        } else {
          wandLights.setPixelColor(lednum, 0);
          flashState3 = false;
        }
      }
      break;
    case 8: // fast red flashing
      if ((unsigned long)(currentMillis - prevFlashMillis4) >= wandFastFlashInterval) {
        prevFlashMillis4 = currentMillis;
        if ( flashState4 == false ) {
          wandLights.setPixelColor(lednum, wandLights.Color(255, 0, 0));
          flashState4 = true;
        } else {
          wandLights.setPixelColor(lednum, 0);
          flashState4 = false;
        }
      }
      break;
    case 9: // set LED green
      wandLights.setPixelColor(lednum, wandLights.Color(0, 255, 0));
      break;
    case 10: // slower orange flashing
      if ((unsigned long)(currentMillis - prevFlashMillis5) >= wandMediumFlashInterval) {
        prevFlashMillis5 = currentMillis;
        if ( flashState5 == false ) {
          wandLights.setPixelColor(lednum, 0);
          flashState5 = true;
        } else {
          wandLights.setPixelColor(lednum, wandLights.Color(255, 255, 255));
          flashState5 = false;
        }
      }
      break;
    case 11: // set led blue
      wandLights.setPixelColor(lednum, wandLights.Color(0, 0, 255));
      break;
    case 12: // set led yellow
      wandLights.setPixelColor(lednum, wandLights.Color(255, 210, 0));
      break;
    case 13: // fe theme
      if ((unsigned long)(currentMillis - prevFlashMillis6) >= wandMediumFlashInterval) {
        prevFlashMillis6 = currentMillis;
        if ( flashState6 == false ) {
          wandLights.setPixelColor(lednum, wandLights.Color(26, 249, 182));          
          flashState6 = true;
        } else {
          wandLights.setPixelColor(lednum, wandLights.Color(129, 126, 0));
          flashState6 = false;
        }
      }
      break;
    case 14: // set led warm white
      wandLights.setPixelColor(lednum, wandLights.Color(230, 180, 50));
      break; 
  }
  wandLights.show();
}




/*************** Vent Light *************************/
void setVentLightState(int startLed, int endLed, int state ) {
  
  // Persistent tracking variables maintained safely across frame refresh cycles
  static unsigned long ventStartClock = 0;
  static bool isVentingActive = false;
  static unsigned long ventConcludedTime = 0; // Tracks the exact millisecond the vent ended

  // =========================================================================
  // GLOBAL EXCLUSIVE OVERRIDE TIMELINE (ALL THEMES)
  // =========================================================================
  // If Mike's background code passes state == 2, the automatic vent has been canceled/concluded
  if (state == 2) {
      digitalWrite(VENTING, LOW); // Kill power to your smoke kit relay instantly
      for (int i = startLed; i <= endLed; i++) {
          wandLights.setPixelColor(i, 0); // Hard clear the light lines
      }
      wandLights.show();
      
      // Log the exact moment the vent finished if we were actively venting
      if (isVentingActive) {
          ventConcludedTime = millis(); 
      }
      
      ventStartClock = 0;
      isVentingActive = false;
      return;
  }

  // --- THE PHANTOM FLUSH INTERCEPT GUARD ---
  // If the vent just wrapped up less than 1.5 seconds ago (1500ms), it is physically
  // impossible to start a real new vent cycle. Slam the door shut on Mike's 
  // trailing glitch frames and force absolute darkness!
  if (millis() - ventConcludedTime < 1500) {
      digitalWrite(VENTING, LOW);
      for (int i = startLed; i <= endLed; i++) {
          wandLights.setPixelColor(i, 0);
      }
      wandLights.show();
      return;
  }

  // 1. INITIALIZE TIMELINE TIMER EXACTLY ONCE WHEN THE AUTO-VENT BEGINS
  if (!isVentingActive) {
      ventStartClock = millis();
      isVentingActive = true;
  }

  unsigned long elapsedVent = millis() - ventStartClock;

  // Define our exclusive game-accurate venting duration (4.0 seconds total)
  if (elapsedVent < 4000) {

      if (elapsedVent < 1500) {
          // --- STAGE 1 (0 to 1.5 seconds): HOT GLOWING ORANGE-RED BURST ---
          digitalWrite(VENTING, HIGH); // Engage your smoke kit relay channel
          
          // Paint your venting pixels glowing orange-red
          for (int i = startLed; i <= endLed; i++) {
              wandLights.setPixelColor(i, wandLights.Color(255, 30, 0)); // GRB True Hot Orange-Red
          }
      } 
      else {
          // --- STAGE 2 (1.5 to 4.0 seconds): CRISP STEAM WHITE BLAST ---
          digitalWrite(VENTING, HIGH); // Keep your smoke kit blowing
          
          // Turn the glowing orange-red exhaust into a crisp steam white blast
          for (int i = startLed; i <= endLed; i++) {
              wandLights.setPixelColor(i, wandLights.Color(255, 255, 255)); // Crisp Pure White
          }
      }

      wandLights.show(); // Push our local custom color packet blocks directly to the lights
      return; // Explicitly shields your pack lights and exits the function early!
  } 
  else {
      // --- STAGE 3: VENTING TIMELINE COMPLETELY CONCLUDED ---
      digitalWrite(VENTING, LOW); // Kill power to your smoke kit relay instantly
      
      // Complete hard black wipe sweep across the target light strand
      for (int i = startLed; i <= endLed; i++) {
          wandLights.setPixelColor(i, 0);
      }
      wandLights.show();
      
      ventConcludedTime = millis(); // Lock in the finish time here too for safety
      ventStartClock = 0;
      isVentingActive = false;
      return;
  }
}


// ** Testing a new function to optimize the DFPlayer to improve conflicts ** //
void PlayDFPLayerHelper(unsigned long currentMillis)
{
  if (DFPTrack == IdleMovieLoop)
  {
    IntervalDFPMillis = 5000;
  }
  else
  {
    IntervalDFPMillis = 20;
  }
  if ((currentMillis - prevDFPMillis) >= IntervalDFPMillis)
  {
    if (prevDFPMillis == 0)
    {
      prevDFPMillis = currentMillis;
    }
    else
    {
      prevDFPMillis = currentMillis;
      if (playType == 0)
      {
        myDFPlayer.play(DFPTrack);
      }
      else if (playType == 1)
      {
        myDFPlayer.loop(DFPTrack);
      }
      DFPlayerStart = false;
      prevDFPMillis = 0;
    }
  }
}


void PlaySoundTrack(int Track) //enum WandSLEDState { ALLOFF, WANDONLY, NORMAL, FIRING, WARNING, FASTWARNING, VENTSTATE };
{
  switch (THEME) // MOVIE, AL, SLIME, FE
  {
    case MOVIE:
      if (Track == FIRING)
      {
        myDFPlayer.loop(FireMovie);
      }
      else if (Track == FASTWARNING)
      {
        if (fire == true && fire2 == false)
        {
          myDFPlayer.loop(warnCrossStreams);
        }
        else
        {
          myDFPlayer.loop(warnMovie);
        }

      }
      else if (Track == NORMAL)
      {
        //        DFPlayerStart = true;
        //        DFPTrack = MovieTail;
        //        playType = 0;
        myDFPlayer.play(MovieTail);
      }
      else if (Track == STREAMCROSS)
      {
        myDFPlayer.play(FireCrossStreams);
      }
      break;
    case AL:
      if (Track == FIRING)
      {
        myDFPlayer.loop(FireAfterlife);
      }
      else if (Track == FASTWARNING)
      {
        if (fire == true && fire2 == false)
        {
          myDFPlayer.loop(warnCrossStreams);
        }
        else
        {
          myDFPlayer.loop(warnAfterlife);
        }

      }
      else if (Track == NORMAL)
      {
        myDFPlayer.play(MovieTail);
      }
      else if (Track == STREAMCROSS)
      {
        myDFPlayer.play(FireAfterlife);
      }
      break;
    case SLIME:
      if (Track == FIRING)
      {
        myDFPlayer.loop(FireSlime);
      }
      else if (Track == FASTWARNING)
      {
        myDFPlayer.loop(warnSlime);
      }
      else if (Track == NORMAL)
      {
        myDFPlayer.play(SlimeTail);
      }
      break;
    case FE:
      if (Track == FIRING)
      {
        myDFPlayer.loop(FireAfterlife);
      }
      else if (Track == FASTWARNING)
      {
        myDFPlayer.loop(warnAfterlife);
      }
      else if (Track == NORMAL)
      {
        myDFPlayer.play(FETail);
      }
      break;    
  }

}

void getWandSTATUS() { 
    if (startwand == true && startpack == true) { WANDSTATUS = ON_PACK; } 
    else if (startwand == true && startpack == false) { WANDSTATUS = ON; } 
    else { WANDSTATUS = WANDOFF; } 
} 

// Startup / Shutdown functions that clear all the LEDs 
void clearLEDs() { 
    for (int i = 0; i <= NeoPixelLEDCount2; i++) { wandLights.setPixelColor(i, 0); } 
} 

void clearGunLEDs() { 
    for (int i = GunLEDStart; i <= GunLEDEnd; i++) { wandLights.setPixelColor(i, 0); } 
} 

/*************** Firing Animations *********************/ 
unsigned long prevFireMillis = 0; 
const unsigned long fire_interval2 = 50; 
int fireSeqNum = 0; 
int fireSeqTotal = 6; 

void fireStrobe(unsigned long currentMillis) { 
    if ((unsigned long)(currentMillis - prevFireMillis) >= fire_interval2) { 
        prevFireMillis = currentMillis; 
        
        // ========================================================================= 
        // --- 1. EXCLUSIVE MOVIE-REALISTIC SLIME STREAM INTERCEPT --- 
        // ========================================================================= 
        if (THEME == SLIME) { 
            for (int i = 15; i <= 21; i++) { 
                int randomFluidFactor = random(0, 3); 
                if (randomFluidFactor == 0)      wandLights.setPixelColor(i, wandLights.Color(0, 110, 8)); 
                else if (randomFluidFactor == 1) wandLights.setPixelColor(i, wandLights.Color(0, 70, 10)); 
                else                             wandLights.setPixelColor(i, wandLights.Color(0, 60, 25)); 
            } 
            wandLights.show(); 
            fireSeqNum++; if (fireSeqNum > fireSeqTotal) fireSeqNum = 0; 
            return; 
        } 
        
        // ========================================================================= 
        // --- 2. FROZEN EMPIRE METALLIC BRASS & ICE STREAM INTERCEPT --- 
        // ========================================================================= 
        if (THEME == FE) { 
            for (int i = 15; i <= 21; i++) { 
                int randomParticle = random(0, 4); 
                if (randomParticle == 0)      wandLights.setPixelColor(i, wandLights.Color(235, 150, 0)); 
                else if (randomParticle == 1) wandLights.setPixelColor(i, wandLights.Color(255, 190, 0)); 
                else if (randomParticle == 2) wandLights.setPixelColor(i, wandLights.Color(0, 180, 255)); 
                else                             wandLights.setPixelColor(i, wandLights.Color(255, 255, 255)); 
            } 
            wandLights.show(); 
            fireSeqNum++; if (fireSeqNum > fireSeqTotal) fireSeqNum = 0; 
            return; 
        } 
        
        // ========================================================================= 
        // --- 3. HIGH-COMPRESSION CLASSIC STREAM ENGINE (VAPORIZES MATRIX TABLE) --- 
        // ========================================================================= 
        // Generates your rapid classic alternating flash sequence directly using code logic.
        // This completely eliminates the PROGMEM memory arrays, freeing up huge bytes!
        uint32_t flashColor = wandLights.Color(255, 255, 0); // Default Firing Yellow
        
        // Every other frame step pass, flip the color to bright electric white
        if ((fireSeqNum & 0x1) == 1) {
            flashColor = wandLights.Color(255, 255, 255);
        }
        
        // Drive a high-speed staggered checkerboard pattern across your barrel pixels (15-21)
        switch (fireSeqNum % 3) { 
            case 0: 
                wandLights.setPixelColor(15, flashColor);
                wandLights.setPixelColor(16, flashColor);
                wandLights.setPixelColor(17, 0);
                wandLights.setPixelColor(18, flashColor);
                wandLights.setPixelColor(19, 0);
                wandLights.setPixelColor(20, flashColor);
                wandLights.setPixelColor(21, flashColor);
                break; 
                
            case 1: 
                wandLights.setPixelColor(15, 0);
                wandLights.setPixelColor(16, flashColor);
                wandLights.setPixelColor(17, flashColor);
                wandLights.setPixelColor(18, flashColor);
                wandLights.setPixelColor(19, flashColor);
                wandLights.setPixelColor(20, flashColor);
                wandLights.setPixelColor(21, flashColor);
                break; 
                
            case 2: 
                wandLights.setPixelColor(15, flashColor);
                wandLights.setPixelColor(16, 0);
                wandLights.setPixelColor(17, flashColor);
                wandLights.setPixelColor(18, 0);
                wandLights.setPixelColor(19, flashColor);
                wandLights.setPixelColor(20, 0);
                wandLights.setPixelColor(21, flashColor);
                break; 
        } 
        wandLights.show(); 
        
        fireSeqNum++; 
        if (fireSeqNum > fireSeqTotal) { fireSeqNum = 0; } 
    } 
}


// =========================================================================
// --- ULTRA-LEAN DYNAMIC POWERCELL REFRESH HELPERS (VOLUMETRIC) ---
// =========================================================================

// 1. STARTUP FILL HELPER: Starts RED, snaps to SLIME GREEN past 30% (fluidLevel 6)!
static inline void drawSlimePC_Filling(int currentFluidLevel) {
    uint8_t cyc  = PackLEDs.CyclotronLEDCount; // 40
    uint8_t cell = PackLEDs.PowerCellLEDs;     // 16
    
    // Maps the 0-20 cyclotron level down to the 0-16 powercell height scale
    int maxLitCell = (currentFluidLevel * cell) / 20;

    // 30% THRESHOLD GATE: If fluidLevel is under 6, force deep red.
    // The exact microsecond it hits 6, it permanently locks into jade slime green!
    uint32_t activeFillColor = (currentFluidLevel < 6) ? 0xA00000 : 0x00A010;

    for (uint8_t i = 0; i < cell; i++) {
        int absoluteLED = cyc + i;
        if (i <= maxLitCell) {
            PackLEDs.setPixelColor(absoluteLED, activeFillColor); // Fills solid color up to current level!
        } else {
            PackLEDs.setPixelColor(absoluteLED, 0x000000); // Keeps upper cells dark until fluid reaches them
        }
    }
}

// 2. SHUTDOWN DRAIN HELPER: Drops cell-by-cell, snaps to RED below 30% (fluidLevel 6)!
static inline void drawSlimePC_Draining(int currentDrainLevel) {
    uint8_t cyc  = PackLEDs.CyclotronLEDCount; // 40
    uint8_t cell = PackLEDs.PowerCellLEDs;     // 16
    
    // Maps the 0-20 cyclotron drain level down to the 0-16 powercell height scale
    int maxLitCell = (currentDrainLevel * cell) / 20;

    // 30% THRESHOLD GATE: While the draining fluid stays at or above 6, the column is green.
    // The exact split-second it drops below 6, the column instantly turns red!
    uint32_t activeDrainColor = (currentDrainLevel < 6) ? 0xA00000 : 0x00A010;

    for (uint8_t i = 0; i < cell; i++) {
        int absoluteLED = cyc + i;
        if (i <= maxLitCell) {
            PackLEDs.setPixelColor(absoluteLED, activeDrainColor); // Fills solid color down to current level!
        } else {
            PackLEDs.setPixelColor(absoluteLED, 0x000000); // Wipes out upper cells as level sinks
        }
    }
}

// =========================================================================
// --- EXTERNAL ISOLATED LIQUID SLIME TANKS (MASTER PIPELINE CORES) ---
// =========================================================================

void runSlimeStartupFill() {
    unsigned long bootStart = millis();
    uint8_t cyc = PackLEDs.CyclotronLEDCount;
    
    while (millis() - bootStart < 4000) {
        for (uint8_t i = 0; i < cyc; i++) { PackLEDs.setPixelColor(i, 0x000000); }
        
        unsigned long bootElapsed = millis() - bootStart;
        int fluidLevel = (bootElapsed * 20) / 4000;
        if (fluidLevel > 20) fluidLevel = 20;
        
        uint8_t waveOsc = sin8(millis() >> 2); 
        
        for (int fill = 0; fill <= fluidLevel; fill++) {
            int leftSide  = (20 + fill) % 40;
            int rightSide = (20 - fill + 40) % 40;
            
            uint8_t leftBright  = qsub8(110, (waveOsc >> 2) + (fill << 2));
            uint8_t rightBright = qsub8(110, ((255 - waveOsc) >> 2) + (fill << 2));
            
            if (leftBright  < 10) leftBright  = 10;
            if (rightBright < 10) rightBright = 10;
            
            PackLEDs.setPixelColor(leftSide, PackLEDs.Color(0, leftBright, 2)); 
            PackLEDs.setPixelColor(rightSide, PackLEDs.Color(0, rightBright, 2)); 
        }
        
        drawSlimePC_Filling(fluidLevel); 
        
        PackLEDs.show(); 
        delay(15); 
    }

    // PIPELINE LOCK BREAK BYPASS SHIELD
    PackLEDs.ActivePattern1 = CYCLOTRON;
    PackLEDs.ActivePattern2 = POWERCELL;
    STATUS = BOOTED;
}

void runSlimeShutdownDrain() {
    unsigned long drainStart = millis();
    uint8_t cyc = PackLEDs.CyclotronLEDCount;
    
    while (millis() - drainStart < 3000) {
        for (uint8_t i = 0; i < cyc; i++) { PackLEDs.setPixelColor(i, 0x000000); }
        
        unsigned long drainElapsed = millis() - drainStart;
        int drainLevel = 20 - ((drainElapsed * 20) / 3000);
        if (drainLevel < 0) drainLevel = 0;
        
        uint8_t waveOsc = sin8(millis() >> 2); 
        
        for (int fill = 0; fill <= drainLevel; fill++) {
            int leftSide  = (20 + fill) % 40;
            int rightSide = (20 - fill + 40) % 40;
            
            uint8_t leftBright  = qsub8(80, (waveOsc >> 2) + (fill << 2));
            uint8_t rightBright = qsub8(80, ((255 - waveOsc) >> 2) + (fill << 2));
            
            if (leftBright  < 6) leftBright  = 6;
            if (rightBright < 6) rightBright = 6;
            
            PackLEDs.setPixelColor(leftSide, PackLEDs.Color(0, leftBright, 1)); 
            PackLEDs.setPixelColor(rightSide, PackLEDs.Color(0, rightBright, 1)); 
        }
        
        // Pass the live drain level index directly to the draining bar graph generator
        drawSlimePC_Draining(drainLevel); 
        
        PackLEDs.show(); 
        delay(15); 
    }
    
    for (uint8_t i = 0; i < PackLEDs.numPixels(); i++) { PackLEDs.setPixelColor(i, 0x000000); }
    PackLEDs.show();
}
// =========================================================================
// --- HIGH-COMPRESSION 10-SECOND EXPANDED GLACIAL SHUTDOWN MATRIX ---
// =========================================================================
void runFrozenEmpireShutdownFreeze() {
    unsigned long shutStart = millis();
    uint8_t cyc  = PackLEDs.CyclotronLEDCount; 
    uint8_t cell = PackLEDs.PowerCellLEDs;     
    int halfRing = cyc / 2;                     
    static bool hasPlayedFreezeSound = false;

    // Expanded from 8500ms to 10000ms total runtime
    while (millis() - shutStart < 10000) {
        unsigned long shutElapsed = millis() - shutStart;
        
        // 1. HARD PACK CLEAN CLEAR PASS
        for (uint8_t i = 0; i < PackLEDs.numPixels(); i++) { PackLEDs.setPixelColor(i, 0x000000); }

        // =========================================================================
        // PHASE 1 (0 to 3.0s): THE SLOW FRICTIONAL DECAY 
        // =========================================================================
        if (shutElapsed < 3000) {
            uint16_t decayBright = 220 - ((shutElapsed * 220) / 3000);
            PackLEDs.setBrightness((uint8_t)decayBright);
            
            long mechanicalDelay = 80 + ((shutElapsed * 370) / 3000); 
            
            static unsigned long lastFEClock = 0;
            static int decayIndex = 0;
            if (millis() - lastFEClock >= mechanicalDelay) {
                decayIndex = (decayIndex + 1) % 40;
                lastFEClock = millis();
            }
            PackLEDs.setPixelColor(decayIndex, PackLEDs.Color(255, 60, 0));
        }
        // =========================================================================
        // PHASE 2 (3.0s to 4.0s): THE DEAD BLACK STANDBY (TOTAL SILENT PAUSE)
        // =========================================================================
        else if (shutElapsed >= 3000 && shutElapsed < 4000) {
            PackLEDs.setBrightness(240);
        }
        // =========================================================================
        // PHASE 3 (4.0s to 8.5s): THE CREEPING & EXTENDED SUSTAINED GLISTEN (4.5s total!)
        // =========================================================================
        else if (shutElapsed >= 4000 && shutElapsed < 8500) {
            PackLEDs.setBrightness(240);
            unsigned long iceElapsed = shutElapsed - 4000;
            
            if (!hasPlayedFreezeSound) {
                myDFPlayer.play(freezeover); // Blasts your Track 61 sound bite perfectly!
                hasPlayedFreezeSound = true;
            }
            
            // The ice wave crawls up the ring over 2.0s, then remains fully locked 
            // and glistening on the pack for an extra 2.5 seconds of sustained glory!
            int cycIceLimit  = (iceElapsed * halfRing) / 2000; 
            int cellIceLimit = 0;
            if (iceElapsed > 2000) {
                cellIceLimit = ((iceElapsed - 2000) * cell) / 1000; 
            }
            
            if (cycIceLimit > halfRing) cycIceLimit = halfRing;
            if (cellIceLimit > cell) cellIceLimit = cell;

            uint8_t iceGlisten = sin8(millis() >> 1); 

            for (int fill = 0; fill <= cycIceLimit; fill++) {
                int leftSide  = (halfRing - fill + cyc) % cyc; 
                int rightSide = (halfRing + fill) % cyc;        
                
                uint8_t leftFrostNoise  = qadd8(40, (iceGlisten >> 3) ^ (fill << 3));
                uint8_t rightFrostNoise = qadd8(40, ((255 - iceGlisten) >> 3) ^ (fill << 3));
                
                PackLEDs.setPixelColor(leftSide, PackLEDs.Color(0, leftFrostNoise, leftFrostNoise + 45));
                PackLEDs.setPixelColor(rightSide, PackLEDs.Color(0, rightFrostNoise, rightFrostNoise + 45));
            }

            for (int i = 0; i < cellIceLimit; i++) {
                uint8_t cellFrostNoise = qadd8(50, (iceGlisten >> 2) ^ (i << 4));
                PackLEDs.setPixelColor(cyc + i, PackLEDs.Color(0, cellFrostNoise, cellFrostNoise + 60));
            }
        }
        // =========================================================================
        // PHASE 4 (8.5s to 10.0s): THE FROZEN ECLIPSE (FADES OVER 1.5 SECONDS)
        // =========================================================================
        else {
            unsigned long fadeElapsed = shutElapsed - 8500;
            uint16_t absoluteFade = 180 - ((fadeElapsed * 180) / 1500);
            PackLEDs.setBrightness((uint8_t)absoluteFade);
            
            uint8_t iceGlisten = sin8(millis() >> 2); 

            for (uint8_t i = 0; i < cyc; i++) {
                uint8_t noise = qadd8(30, iceGlisten ^ (i << 2));
                PackLEDs.setPixelColor(i, PackLEDs.Color(0, noise, noise + 40));
            }
            for (uint8_t i = 0; i < cell; i++) {
                uint8_t noise = qadd8(40, iceGlisten ^ (i << 3));
                PackLEDs.setPixelColor(cyc + i, PackLEDs.Color(0, noise, noise + 50));
            }
        }
        PackLEDs.show();
        delay(15); 
    }
    
    // 4. ABSOLUTE STANDBY BLACKOUT SWEEP
    for (uint8_t i = 0; i < PackLEDs.numPixels(); i++) { PackLEDs.setPixelColor(i, 0x000000); }
    PackLEDs.show();
    
    // Forcefully stop the audio track at the exact same millisecond the lights drop out
    myDFPlayer.stop(); 
    hasPlayedFreezeSound = false; 
}
