/****************************************************************************************
   Michael Simone - Arduino Source for 2020 Ghostbusters Proton Pack
   This is a modified Adafruit library to handle the routine operations for both the Cyclotron and Powercell.
   The following are the pattern types supported:
*/
enum  pattern { NONE, POWERCELL, POWERCELL_BOOT, CYCLOTRON, CYCLOTRON_BOOT, POWERDOWNPACK, VENT };
// Patern directions supported:
enum  direction { FORWARD, REVERSE };

// NeoPattern Class - derived from the Adafruit_NeoPixel class
class NeoPatterns : public Adafruit_NeoPixel
{
    void Increment();
    void IncrementC();
    void IncrementPC();

  public:

    // *** Pattern variables for both the Cyclotron and Powercell
    pattern  ActivePattern1;        // which Cycltron pattern is running
    pattern  ActivePattern2;        // which Powercell pattern is running

    direction Direction;            // direction to run the pattern

    /*
       The following are interval variables to manage timing and the change of timing during firing
    */

    unsigned long Interval;         // Cyclotron milliseconds between updates (These are set in the main program)
    unsigned long IntervalChange;
    unsigned long Interval2;        // Cyclotron milliseconds between updates (These are set in the main program)
    unsigned long lastUpdateC;      // last update of position
    unsigned long lastUpdatePC;     // last update of position
    uint8_t themeMode;

    // Added these variables to handle the change in fading speeds when firing
    bool fadeComplete = false;
    bool IntervalChangeFlag = false;
    bool AfterLifeFiring = false;
    uint8_t mytime;

    /*
       The following provide an index position of the LED's to determine which one you want to change in the loop sequence
    */

    uint16_t IndexC;                // current step within the pattern (Cyclotron)
    uint8_t  IndexPC;               // current step within the pattern (PowerCell)

    uint16_t TotalStepsC;           // total number of steps in the Cyclotron pattern
    uint16_t TotalStepsPC;          // total number of steps in the PowerCell pattern

    uint32_t Color1, Color2;        // What colors are in use
    int fadeStep = 0;               // state variable for fade function
    uint16_t PCSegIndex;            //

    /*
       Cyclotron & Powercell references
    */

    const uint8_t CyclotronLEDs = 40;
    const uint8_t PowerCellLEDs = 16;

    uint16_t IndexCLEDArray;
    const uint8_t   NUM_LEDS = 40;
    const uint8_t  CyclotronLEDCount = 40;
    const int CyclotronLEDArray[40] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    /*
        CYCLOTRON LED Pattern (Note: LED reference will still be 0-19, timing will reference 31 spots)
        0 - 4 LED (Lower right Cyclotron Lens)
        5 BLANK (No LED's)
        6-10 LED  (Lower left Cyclotron Lens)
        11-13 BLANK (No LED's)
        14 - 18 LED (Upper left Cyclotron Lens)
        19 - 22 BLANK (No LED's)
        23 - 27 LED (Upper right Cyclotron Lens)
        28-30 BLANK (No LED's)
    */

    bool cycNormalStart = false;      // Used on the first routine to clear all LEDs before you start the sequence

    /*
       Call back functions to let you know when a routine is complete E.g. let you know when the pack is powered up or down.
    */

    void (*OnCompleteC)();  // Callback on completion of pattern
    void (*OnCompletePC)();  // Callback on completion of pattern

    // Constructor - calls base-class constructor to initialize strip
    NeoPatterns(uint16_t pixels, uint8_t pin, uint8_t type, void (*callback)())
      : Adafruit_NeoPixel(pixels, pin, type)
    {
      //OnCompleteC = callback;
      OnCompletePC = callback;
    }

    /*
        Main Update that gets called to refresh all your LED's, this checks the routine
        and calls the appropriate updates.
    */
void NeoPatterns::Update() {
  
  // =========================================================================
  // --- INTEGRATED MUSIC/DISCO MODE SYNC MASTER CLOCK ---
  // =========================================================================
  // Linked directly to your main tab's real-time music trigger flag.
  extern bool musicmodestart;

  if (musicmodestart == true) {
      static unsigned long lastCycDiscoTick = 0;
      static unsigned long lastCellDiscoTick = 0;
      
      static int cycDiscoIndex = 0;   // Cyclotron step tracker (0 to 39)
      static int cellDiscoIndex = 0;  // Power cell stack height tracker (1 to 16)
      
      // Standalone hex colors to bypass class scope barriers completely
      static uint32_t currentDiscoColor = 0xFF00FF; // Starting Neon Magenta
      
      static const uint32_t partyColors[] = {
          0xFF00FF,   // Neon Magenta
          0x00FFFF,   // Electric Cyan
          0xFFFF00,   // Electric Gold
          0x00FF00,   // Radioactive Green
          0xFF0064,   // Hot Pink
          0x0064FF,   // Laser Blue
          0xC800FF,   // Cyber Purple
          0xFF5000    // Bright Tangerine
      };
      static int lastColorRoll = 0;

      // A. CYCLOTRON CLOCK (Ticks every 15ms -> 40 steps = 600ms total revolution)
      if (millis() - lastCycDiscoTick >= 15) {
          cycDiscoIndex = (cycDiscoIndex + 1) % 40;
          lastCycDiscoTick = millis();
      }

      // B. POWERCELL CLOCK (Ticks every 37.5ms -> 16 steps = 600ms total fill stack)
      if (millis() - lastCellDiscoTick >= 37) {
          cellDiscoIndex++;
          
          // The exact microsecond pass both light strands hit 100% completion together...
          if (cellDiscoIndex > 16) {
              cellDiscoIndex = 1; // Drop power cell back down to the first bar
              
              // Roll both strands into a brand new, matching random neon party color!
              int newColorRoll = random(0, 8);
              while (newColorRoll == lastColorRoll) { 
                  newColorRoll = random(0, 8);
              }
              currentDiscoColor = partyColors[newColorRoll];
              lastColorRoll = newColorRoll;
          }
          lastCellDiscoTick = millis();
      }

      // C. RENDER: WIPE PACK AND RE-DRAW THE SYNCHRONIZED CHASE WHEELS
      for (uint8_t i = 0; i < numPixels(); i++) {
          setPixelColor(i, 0x000000); // Wipe frame pack black
      }

      // D. DRAW DISCO CYCLOTRON TRAIL (5 LEDs Wide)
      for (int w = 0; w < 5; w++) {
          int trailingIndex = (cycDiscoIndex - w + 40) % 40;
          uint8_t r = (uint8_t)((currentDiscoColor >> 16) & 0xFF);
          uint8_t g = (uint8_t)((currentDiscoColor >> 8) & 0xFF);
          uint8_t b = (uint8_t)(currentDiscoColor & 0xFF);
          
          r = map(w, 0, 5, r, r / 4);
          g = map(w, 0, 5, g, g / 4);
          b = map(w, 0, 5, b, b / 4);
          
          setPixelColor(trailingIndex, Color(r, g, b));
      }

      // E. DRAW MATCHING BUILDING POWERCELL
      for (int i = 0; i < cellDiscoIndex; i++) {
          setPixelColor(40 + i, currentDiscoColor); // Fills blue row with exact matching hex color
      }

      show();
      return; // Freeze execution here and shield your weapons code while music plays!
  }
  // =========================================================================


  // --- ORIGINAL STOCK RUNNING CLOCKS (Left 100% native and untouched!) ---
  if ((millis() - lastUpdateC) > Interval) // Time to update Cyclotron ?
  {
    lastUpdateC = millis();
    switch (ActivePattern1) {
      case CYCLOTRON:
        CyclotronUpdate();
        break;
      case CYCLOTRON_BOOT:
        CyclotronBootUpdate();
        break;
      case VENT:
        break;
      case POWERDOWNPACK:
        break;
      default:
        break;
    }
  }

  if ((millis() - lastUpdatePC) > Interval2) // Time to update Cyclotron PowerCell?
  {
    lastUpdatePC = millis();
    switch (ActivePattern2) {
      case POWERCELL:
        PowercellUpdate();
        break;
      case POWERCELL_BOOT:
        PowercellBootUpdate();
        break;
      case POWERDOWNPACK:
        PowerDownUpdate();
        break;
      case VENT:
        VentPackUpdate();
      default:
        break;
    }
  }
}

    /*
        Initialize for the Powercell Boot
    */
    // =========================================================================
    // --- MASTER POWERCELL BOOT INITIALIZATION GATEWAY (FREEZE SHIELD) ---
    // =========================================================================
    void PowercellBoot(uint32_t color1, uint32_t interval, direction dir = REVERSE) { 
        // --- LIQUID SLIME UN-BREAKABLE INITIALIZATION SHIELD ---
        // If the main sketch calls this boot init pass while sitting in Slime Mode,
        // we forcefully hijack the indices and direct them straight to active running!
        // This completely prevents the blue streak index dump and the cyclotron freeze.
        if (themeMode == 2) {
            ActivePattern2 = POWERCELL;
            Interval2 = interval;
            TotalStepsPC = CyclotronLEDCount + PowerCellLEDs;
            Color2 = color1;
            IndexPC = CyclotronLEDCount; // Lock cleanly to the first powercell LED segment (40)
            Direction = FORWARD;         // Keep it marching forward natively
            return;                      // Escape immediately to block the rendering collision!
        }

        // ** Original native reverse direction boot parameters left stock for Movie/AL/FE ** //
        ActivePattern2 = POWERCELL_BOOT; 
        Interval2 = interval; 
        PCSegIndex = 0; 
        TotalStepsPC = CyclotronLEDCount + PowerCellLEDs; 
        Color2 = color1; 
        IndexPC = TotalStepsPC; 
        Direction = dir; 
    } 

    /* Initialize for the Powercell Normal State */ 
    void Powercell(uint32_t color1, uint32_t interval, direction dir = FORWARD) { 
        // ** Forward direction, reset the powercell index variables ** // 
        ActivePattern2 = POWERCELL; 
        Interval2 = interval; 
        TotalStepsPC = CyclotronLEDCount + PowerCellLEDs; 
        Color2 = color1; 
        IndexPC = CyclotronLEDCount; 
        Direction = dir; 
    }


    /*
        Initialize Cyclotron Boot Cycle
    */
    void CyclotronBoot(uint32_t color1, uint32_t interval, uint8_t tmode)
    {
      // ** reset the cyclotron index variables ** //
      ActivePattern1 = CYCLOTRON_BOOT;
      themeMode = tmode;
      Interval = interval;
      TotalStepsC = 4;
      Color1 = color1;
      IndexC = 0;
      fadeStep = 0;
    }

    /*
       Initialize Normal Cyclotron Cycle
    */
    void Cyclotron(uint32_t color1, uint32_t interval, uint8_t tmode)  //enum PackTheme { MOVIE, AL, SLIME, MESON, STASIS, FE };
    {
      // ** reset the cyclotron index variables ** //
      themeMode = tmode;
      ActivePattern1 = CYCLOTRON;
      TotalStepsC = CyclotronLEDs;
      if (themeMode == 1)
      {
        Interval = 5;
      }
      else if (themeMode == 3){ //Speed up FE a little
        Interval = 80;
      }
      else
      {
        Interval = interval;
      }

      fadeStep = 0;
      cycNormalStart = false;           // has the routine started yet? ( used to clear LED's and start the cycle again )
      fadeComplete = false;

      /*
        Changes the cyclotron to the THEME colors
      */
      switch (themeMode)
      {
        case 0:
          Color1 = Wheel(255); //Red
          break;
        case 1:
          Color1 = Wheel(255); //Red
          break;
        case 3:
          Color1 = Wheel(42); //Yellow
          break;
        case 4:
          Color1 = Wheel(170); //Blue
          break;
        case 5:          
          Color1 = Wheel(40); //Yellow (sparks)
          break;
      }
    }

    /*
      Initialize Venting
    */
    void VentPack()
    {
      ActivePattern1 = VENT;
      ActivePattern2 = VENT;
    }

    /*
      Initialize Powerdown Sequence
    */
    void PowerDown(uint8_t interval)
    {
      ActivePattern1 = POWERDOWNPACK;
      Interval = interval;
      TotalStepsC = CyclotronLEDs;
      IndexC = 0;
      ActivePattern2 = POWERDOWNPACK;
      Interval2 = 100;
      TotalStepsPC = 35;
      IndexPC = 0;
      Direction = REVERSE;
    }

    /*
      Update the PowerCell LEDs using the Boot Sequence
    */
    // =========================================================================
    // --- MASTER SINGLE-INSTANCE POWERCELL BOOT HANDLER ---
    // =========================================================================
    void PowercellBootUpdate() {
        // =========================================================================
        // --- LIQUID SLIME SEAMLESS BOOT LOCK SHIELD ---
        // =========================================================================
        // The exact millisecond our startup fill finishes, if the code tries to run 
        // the boot loop for Theme 2, we forcefully bypass it to stop the cyclotron freeze!
        if (themeMode == 2) {
            ActivePattern2 = POWERCELL; // Force handoff to your active normal sequence instantly
            return;                     // Instant exit: Prevents the conflicting show() from firing!
        }

        for (uint8_t i = CyclotronLEDCount; i < CyclotronLEDCount + PowerCellLEDs; i++) { 
            if (i == IndexPC) // Scan Pixel to the right 
            { 
                setPixelColor(i, Color2); 
            } 
            else { 
                for (uint8_t j = CyclotronLEDCount + PCSegIndex; j < CyclotronLEDCount + PowerCellLEDs; j++) { 
                    if (j != IndexPC ) { 
                        setPixelColor(j, Color(0, 0, 0)); 
                    } 
                } 
            } 
        } 
        show(); 
        IncrementPC(); 
    } 

    // =========================================================================
    // --- MASTER SINGLE-INSTANCE NORMAL RUNNING POWERCELL HANDLER ---
    // =========================================================================
    void PowercellUpdate() { 
        for (uint8_t i = CyclotronLEDCount; i < CyclotronLEDCount + PowerCellLEDs; i++) { 
            if (i == IndexPC) // Scan Pixel to the right 
            { 
                setPixelColor(i, Color2); 
            } 
            if (IndexPC == (CyclotronLEDCount + PowerCellLEDs - 1)) { 
                for (uint8_t j = CyclotronLEDCount; j < CyclotronLEDCount + PowerCellLEDs - 1; j++) { 
                    setPixelColor(j, Color(0, 0, 0)); 
                } 
            } 
        } 
        show(); 
        IncrementPC(); 
    }


    /*
      Update the Cyclotron using the Boot Sequence
    */
    void CyclotronBootUpdate()
    {
// ** Fade in the correct THEME color ** // 
  switch (themeMode) { 
    
    // =========================================================================
    case 1: {
        // 1. HARD BLOCK BACKGROUND CODE: Wipe all 40 pixels clean every frame
        for (uint8_t i = 0; i < 40; i++) {
            setPixelColor(i, Color(0, 0, 0));
        }

        // Persistent variables that track real-world clock time across frame updates
        static unsigned long bootStartClock = 0;

        // Instantly lock in our unique animation start time the millisecond the boot begins
        if (bootStartClock == 0) {
            bootStartClock = millis();
        }

        unsigned long elapsedBoot = millis() - bootStartClock;

        // --- STAGE A: INITIAL 1-LED BRIGHTNESS FADE-IN (0 to 1500ms) ---
        // Stays stationary at slot 0 for 1.5 seconds, fading from 0 to full power.
        uint8_t maxRedValue = 170;
        if (elapsedBoot < 1500) {
            maxRedValue = map(elapsedBoot, 0, 1500, 0, 170);
        }

        // --- STAGE B: ULTRA-SLOW START TO SMOOTH HIGH-SPEED SPRINT ---
        int gyroDot = 0;          
        int currentSolidTail = 1; 

        if (elapsedBoot >= 1500 && elapsedBoot < 12000) {
            // Normalize our active sprinting timeline (0ms to 10500ms over the runway)
            unsigned long sprintTime = elapsedBoot - 1500; 

            // --- RE-CALIBRATED SMOOTH SPEED RAMPER ---
            // Lowered the starting factor to 12 so Lap 1 starts significantly slower!
            // The cubic divisor is adjusted to blend perfectly, ensuring it crawls at first, 
            // but ramps up smoothly into that intense 3.0 revs/sec surge by the end.
            unsigned long fluidStepsPassed = (sprintTime * 12 / 1000) + ((sprintTime * sprintTime * sprintTime) / 105000000UL);
            gyroDot = fluidStepsPassed % 40; 
            
            // CLEANER PLASMA TRAIL BUILD: Smoothly expands trail from 1 up to 12 solid red LEDs
            currentSolidTail = map(elapsedBoot, 1500, 12000, 1, 12);
        } 
        else if (elapsedBoot >= 12000) {
            // TARGET ACCELERATION MET: Lock to exactly 3.0 full revolutions per second!
            // 3 revs/sec on a 40-LED ring requires exactly 120 updates every 1000ms.
            unsigned long runningTime = elapsedBoot - 12000;
            gyroDot = ((runningTime * 120) / 1000) % 40; 
            currentSolidTail = 12; // Holds the full 12-LED wide plasma blur at max velocity
        }

        // 2. DRAW THE UNIFIED PERIMETER STREAM BEHIND THE LEADING HEAD PIXEL
        for (int i = 0; i < currentSolidTail; i++) {
            // Subtracting 'i' forces the tail to trail backward behind the front moving dot
            int trailingIndex = (gyroDot - i + 40) % 40;
            
            // Set to your clean GRB True Red configuration color layout value
            setPixelColor(trailingIndex, Color(maxRedValue, 0, 0)); 
        }

        // --- UN-BREAKABLE RESET FOR NEXT SOFT BOOT ---
        if (elapsedBoot > 13000) {
            bootStartClock = 0;
        }

        // 3. THE UN-BREAKABLE CODE SHIELD: Refresh the lights and exit the case block IMMEDIATELY!
        show(); 
        return; 
    }

    // =========================================================================
    // ORIGINAL MIKE S11 THEME BOOTS (Left completely stock and untouched)
    // =========================================================================
    case 0: 
      fade(0, 255, 0, 0, 0, 0, 200, 0, CyclotronLEDCount - 1); 
      IncrementC();
      break; 
  } 
  
  show(); 
      IncrementC();
    }

    /*
      Update the Cyclotron using the Normal Sequence
    */
void CyclotronUpdate() { 
    
    // ========================================================================= 
    // --- EXCLUSIVE AFTERLIFE KINETIC ENGINE SPOOL-DOWN INTERCEPT --- 
    // ========================================================================= 
    // This looks strictly at the library's own internal, native pattern state!
    // Because it checks ActivePattern1 locally, it is 100% immune to main-page variable
    // conflicts, fixing your weapon firing loops instantly with zero external dependencies!
    if (themeMode == 1 && ActivePattern1 == POWERDOWNPACK) {
      // 1. HARD BLOCK BACKGROUND ANIMATIONS: Wipe all 40 pixels clean every frame 
      for (uint8_t i = 0; i < 40; i++) { 
          setPixelColor(i, Color(0, 0, 0)); 
      } 

      static unsigned long shutdownStartClock = 0; 
      if (shutdownStartClock == 0) { 
          shutdownStartClock = millis(); 
      } 

      unsigned long elapsedShutdown = millis() - shutdownStartClock; 

      if (elapsedShutdown < 4500) { 
          unsigned long fluidStepsPassed = ((elapsedShutdown * 120) / 1000) - ((elapsedShutdown * elapsedShutdown * elapsedShutdown) / 90000000UL); 
          int gyroDot = (40 - (fluidStepsPassed % 40)) % 40; 

          int currentSolidTail = map(elapsedShutdown, 0, 4500, 12, 1); 
          if (currentSolidTail < 1) currentSolidTail = 1; 

          uint8_t maxRedValue = 170; 
          if (elapsedShutdown > 3000) { 
              maxRedValue = map(elapsedShutdown, 3000, 4500, 170, 0); 
          } 

          for (int i = 0; i < currentSolidTail; i++) { 
              int trailingIndex = (gyroDot - i + 40) % 40; 
              setPixelColor(trailingIndex, Color(maxRedValue, 0, 0)); 
          } 
          show(); 
          return; 
      } else { 
          for (uint8_t i = 0; i < 40; i++) { 
              setPixelColor(i, Color(0, 0, 0)); 
          } 
          show(); 
          shutdownStartClock = 0; 
          return; 
      } 
  } 

  // ========================================================================= 
  // --- ORIGINAL MIKE S11 RUNNING ROUTINES (Theme 1: Afterlife Running) --- 
  // ========================================================================= 
  if (themeMode == 1) { 
      circring(); 
  } 
        // ========================================================================= 
        // THEME MODE 2: RE-CALIBRATED DEEP-HYDRO RUNTIME ENGINE (MAX FLUIDITY FIXED)
        // ========================================================================= 
        else if (themeMode == 2) { 
            static unsigned long lastSlimeUpdate = 0; static int slimePumpIndex = 0; static unsigned long lastSloshTime = 0; static uint8_t baselineBright = 45; 
            if (millis() - lastSlimeUpdate >= 125) { slimePumpIndex = (slimePumpIndex + 1) % 40; lastSlimeUpdate = millis(); } 
            if (millis() - lastSloshTime >= 650) {
                int sloshShift = random(-12, 13); int newBright = baselineBright + sloshShift;
                if (newBright < 20) newBright = 20; if (newBright > 65) newBright = 65; baselineBright = (uint8_t)newBright; lastSloshTime = millis();
            } 
            for (uint8_t i = 0; i < 40; i++) { setPixelColor(i, Color(0, baselineBright, 4)); } 
            for (int s = 0; s < 2; s++) { 
                int leadPivot = (slimePumpIndex + (s * 20)) % 40; 
                for (int w = 0; w < 5; w++) { 
                    int trailingWaveIndex = (leadPivot - w + 40) % 40; 
                    
                    // ULTRA-FLUID MATH SHIELD: Bypasses the heavy library map() function,
                    // but uses high-density bit shifting to calculate a smooth liquid trail!
                    uint8_t waveBright = 140 - ((w * 120) >> 3); 
                    
                    setPixelColor(trailingWaveIndex, Color(0, waveBright, 10)); 
                } 
            } 
            for (uint8_t b = 0; b < 3; b++) { 
                uint8_t randomBubblePixel = random(0, 40); 
                
                // RESTORED PARTICLE PHYSICS: Full 50/50 balance completely eliminates blotchiness!
                if (random(0, 2) == 0) { 
                    setPixelColor(randomBubblePixel, Color(0, 70, 10)); 
                } else { 
                    setPixelColor(randomBubblePixel, Color(0, 60, 25)); 
                } 
            } 
            PowercellUpdate(); 
        } // <--- MASTER ENGIN SHIELD: This single brace cleanly snaps the Slime theme block closed!


  // ========================================================================= 
  else if (themeMode == 3){ 
      circring_fe(); 
  } 
  // =========================================================================
  // THEME MODE 0: FINAL HARDWARE COMPENSATED GRAPHICS ('84 MOVIE MODE)
  // =========================================================================
  else if (themeMode == 0) { 
      extern unsigned int cycIdleRate[]; 
      extern uint8_t THEME;

      static unsigned long lastLensSwitch = 0;
      static int activeLens = 0;

      unsigned int lensSpeedDelay = cycIdleRate[THEME] * 9; 
      if (lensSpeedDelay < 450) lensSpeedDelay = 1800; 

      if (millis() - lastLensSwitch >= lensSpeedDelay) {
          activeLens = (activeLens + 1) % 4; 
          lastLensSwitch = millis();
      }

      for (uint8_t i = 0; i < 40; i++) {
          setPixelColor(i, Color(0, 0, 0));
      }

      // --- THE PERFECT HARDWARE ALIGNMENT ARRAY MAP ---
      int lensCenters[] = {3, 14, 22, 33}; 
      int lensCenterIndex = lensCenters[activeLens];

      // Base 3-LED block boundaries centered exactly on your housings
      int leftPixel  = (lensCenterIndex - 1 + 40) % 40;
      int centerPixel = lensCenterIndex;
      int rightPixel = (lensCenterIndex + 1) % 40;

      // Fire the base 3-LED core block at maximum 255 movie brightness
      setPixelColor(leftPixel,   Color(255, 0, 0));
      setPixelColor(centerPixel, Color(255, 0, 0));
      setPixelColor(rightPixel,  Color(255, 0, 0));

      // --- DYNAMIC OFF-CENTER COMPENSATION GATES ---
      
      // 1. FIXED: Top Right (Slot 0) 5-LED MASTER ARC EXPANSION
      // Extends an additional 2 pixels forward (+2 and +3) clockwise to cleanly fill out toward the Bottom Right!
      if (activeLens == 0) {
          int extraForwardPixel1 = (lensCenterIndex + 2) % 40;
          int extraForwardPixel2 = (lensCenterIndex + 3) % 40;
          setPixelColor(extraForwardPixel1, Color(255, 0, 0));
          setPixelColor(extraForwardPixel2, Color(255, 0, 0));
      }

      // 2. Bottom Right (Slot 1) 5-LED MASTER ARC EXPANSION
      if (activeLens == 1) {
          int extraTrailingPixel = (lensCenterIndex - 2 + 40) % 40; // Widens up toward Top Right
          int extraForwardPixel  = (lensCenterIndex + 2) % 40;        // Widens down toward Bottom Left
          setPixelColor(extraTrailingPixel, Color(255, 0, 0));
          setPixelColor(extraForwardPixel,  Color(255, 0, 0));
      }

      // 3. Bottom Left (Slot 2) 4-LED Expansion 
      if (activeLens == 2) {
          int extraForwardPixel = (lensCenterIndex + 2) % 40;
          setPixelColor(extraForwardPixel, Color(255, 0, 0));
      }

      // 4. Top Left (Slot 3) 4-LED Expansion 
      if (activeLens == 3) {
          int extraTrailingPixel = (lensCenterIndex - 2 + 40) % 40;
          setPixelColor(extraTrailingPixel, Color(255, 0, 0));
      }

      IncrementC(); 
  }
  // =========================================================================
  // FALLBACK CATCH: NATIVE MIKE S11 CHASE ROUTINES (Theme 3, Theme 4, etc.)
  // =========================================================================
  else {
      for (uint8_t i = 0; i < CyclotronLEDs; i++) { 
          if (i == IndexC) { 
              if (CyclotronLEDArray[IndexC] == 1) { 
                  setPixelColor(IndexCLEDArray, Color1); 
              } 
          } else { 
              if (CyclotronLEDArray[i] == 1) { 
                  if (i < CyclotronLEDCount) { 
                      setPixelColor(i, DimColor(getPixelColor(i))); 
                  } 
              } 
          } 
      } 
      IncrementC(); 
  }
  show(); 
}



    /*
       Venting Pack LED Update Function
    */
void VentPackUpdate() { 
  for (uint8_t i = 0; i < CyclotronLEDs; i++) { 
      setPixelColor(i, Color1); 
  } 
  for (uint8_t i = CyclotronLEDCount; i < CyclotronLEDCount + PowerCellLEDs; i++) { 
      setPixelColor(i, Color2); 
  } 
  show(); 
}

    /*
       Power down LED Update Function
    */
    void PowerDownUpdate()
    {
  // Persistent tracking variables maintained safely across frame refresh cycles 
  static unsigned long shutdownStartClock = 0; 
  static bool isAfterlifeStopping = false;
  static bool shutdownDone = false; // The gate check that completely stops the freezing lockups!
  static unsigned long lastFrameRunTime = 0; // Tracks the exact millisecond this function last executed
  static unsigned long lastStepTime = 0;     // Tracks individual step intervals for our slow crawl
  static int gyroDot = 0;                    // Our persistent clockwise tracking position index

  // =========================================================================
  // --- UN-LOCKABLE TIMEOUT WATCHDOG RESET INTERCEPT ---
  // =========================================================================
  if (millis() - lastFrameRunTime > 2500) {
      shutdownStartClock = 0;
      isAfterlifeStopping = false;
      shutdownDone = false; 
  }
  
  lastFrameRunTime = millis();

  // --- THE SHUTDOWN ESCAPE SHIELD ---
  if (shutdownDone == true) {
      for (uint8_t i = 0; i < 40; i++) {
          setPixelColor(i, Color(0, 0, 0));
      }
      uint8_t cellStart = CyclotronLEDCount;
      uint8_t cellEnd = CyclotronLEDCount + PowerCellLEDs;
      for (uint8_t i = cellStart; i < cellEnd; i++) {
          setPixelColor(i, Color(0, 0, 0));
      }
      show();
      IncrementPC();
      return;
  }

  // =========================================================================
  // CONDITION A: IF IN AFTERLIFE THEME, RUN THE STEP-MAPPED TIMELINE
  // =========================================================================
  if (themeMode == 1) { 

      // 1. HARD BLOCK BACKGROUND ANIMATIONS: Wipe all 40 cyclotron pixels clean every frame 
      for (uint8_t i = 0; i < 40; i++) { 
          setPixelColor(i, Color(0, 0, 0)); 
      } 

      // Initialize our countdown timer exactly once when the switch clicks off
      if (!isAfterlifeStopping) { 
          shutdownStartClock = millis(); 
          isAfterlifeStopping = true;
          shutdownDone = false;
          gyroDot = 0;
          lastStepTime = millis();
      } 

      unsigned long elapsedShutdown = millis() - shutdownStartClock; 

      // TIMELINE RANGE: LOCKED AT EXACTLY 10.0 SECONDS FOR YOUR SOUND FILE
      if (elapsedShutdown < 10000) { 
          
          unsigned int calculatedDelay = 2; // Default base warp speed delay (2ms per step)
          int currentSolidTail = 12;        // Default starting tail length
          uint8_t maxRedValue = 170;        // Default starting red power
          bool useCurveMath = false;        // Selects your preferred flying chaos curve

          // --- PHASE 1 (0 to 3.0 seconds): THE CHAOTIC HIGH-SPEED SURGE ---
          if (elapsedShutdown < 3000) {
              calculatedDelay = 2;          // Runs at absolute maximum processor velocity
              currentSolidTail = 12;        // Holds a thick stream array block
              useCurveMath = true;          // ENGAGE YOUR PREFERRED CHAOS SURGE MATHEMATICS
          }
          // --- PHASE 2 (3.0 to 4.5 seconds): 12 LED SOLID PLASMA TRAIL ---
          else if (elapsedShutdown >= 3000 && elapsedShutdown < 4500) {
              useCurveMath = false;
              currentSolidTail = 12;
              calculatedDelay = map(elapsedShutdown, 3000, 4500, 2, 30);
          }
          // --- PHASE 3 (4.5 to 5.5 seconds): STANCE DOWN TO 6 LEDs ---
          else if (elapsedShutdown >= 4500 && elapsedShutdown < 5500) {
              useCurveMath = false;
              currentSolidTail = 6;
              calculatedDelay = map(elapsedShutdown, 4500, 5500, 30, 55);
          }
          // --- PHASE 4 (5.5 to 6.5 seconds): STANCE DOWN TO 3 LEDs ---
          else if (elapsedShutdown >= 5500 && elapsedShutdown < 6500) {
              useCurveMath = false;
              currentSolidTail = 3;
              calculatedDelay = map(elapsedShutdown, 5500, 6500, 55, 75);
          }
          // --- PHASE 5 (6.5 to 10.0 seconds): 1 LONE LED CLOCKWISE CRAWL & FADE ---
          else {
              useCurveMath = false;
              currentSolidTail = 1;
              
              if (elapsedShutdown < 8500) {
                  // Decelerate the single tracking dot smoothly out to your perfect 110ms chug
                  calculatedDelay = map(elapsedShutdown, 6500, 8500, 75, 110);
              } else {
                  calculatedDelay = 110;       // Holds your absolute perfect 110ms crawling velocity
                  // Smoothly dim the tracking LED to total dark over the final 1.5 seconds
                  maxRedValue = map(elapsedShutdown, 8500, 10000, 170, 0);
              }
          }

          // --- 2. CALCULATE PIXEL STEP ROTATION INDEX POSITION ---
          if (useCurveMath) {
              unsigned long fluidStepsPassed = ((elapsedShutdown * 120) / 1000) - ((elapsedShutdown * elapsedShutdown * elapsedShutdown) / 29500000UL);
              gyroDot = (40 - (fluidStepsPassed % 40)) % 40; 
              lastStepTime = millis(); 
          } 
          else {
              // UNIFORM SEQUENTIAL CLOCKWISE PROGRESSION TIMER
              if (millis() - lastStepTime >= calculatedDelay) {
                  gyroDot = (gyroDot + 1) % 40; 
                  lastStepTime = millis();
              }
          }

          // --- 3. DRAW THE ACTIVE LIGHT PACKETS TO STRIP BUFFER ---
          for (int i = 0; i < currentSolidTail; i++) { 
              // Subtracting 'i' forces extra pixels to trail cleanly behind the clockwise path
              int trailingIndex = (gyroDot - i + 40) % 40; 
              setPixelColor(trailingIndex, Color(maxRedValue, 0, 0)); 
          } 
          
          // Clear the blue powercell rows completely during the active deceleration spin 
          uint8_t cellStart = CyclotronLEDCount;
          uint8_t cellEnd = CyclotronLEDCount + PowerCellLEDs;
          for (uint8_t i = cellStart; i < cellEnd; i++) {
              setPixelColor(i, Color(0, 0, 0));
          }

          show(); 
          return; // Stay trapped inside this shield until the 10.0s countdown completes!
      } 
      else { 
          // --- STAGE 6: SHUTDOWN COMPLETELY CONCLUDED --- 
          for (int i = 0; i < numPixels(); i++) { 
              setPixelColor(i, Color(0, 0, 0)); 
          } 
          show(); // Push an instant, absolute black-out frame right to the strip
          
          shutdownDone = true;
          shutdownStartClock = 0; 
          isAfterlifeStopping = false; 

          IncrementPC(); 
          return; 
      }
  }

  // =========================================================================
  // CONDITION B: IF NOT IN AFTERLIFE MODE, RUN MIKE'S STOCK SHUTDOWN FADE
  // =========================================================================
  if (themeMode != 1) {
      for (int i = 0; i < numPixels(); i++) { 
          setPixelColor(i, DimColor(getPixelColor(i))); 
      } 
      show(); 
      IncrementPC(); 
  }
}
    /*
       Change the time interval of the powercell during firing
    */
    void PowercellInterval(uint32_t interval)
    {
      Interval2 = interval;
    }

    // Reverse pattern direction
    void Reverse()
    {
      if (Direction == FORWARD)
      {
        Direction = REVERSE;
        IndexC = TotalStepsC - 1;
      }
      else
      {
        Direction = FORWARD;
        IndexC = 0;
      }
    }

    /*
       Change the time interval of the cyclotron during firing
    */
    void CyclotronInterval(uint8_t interval)
    {
      if (themeMode == 1)
      {
        setBrightness(240);
      }
      else
      {
        Interval = interval;
      }
    }

    /*
       Change the cyclotron intervals
    */
    void IntervalChangeCall()
    {
      Interval = IntervalChange;
      //FadeCyc = FadeCycChange;
    }

    /*
       The following are support functions from Adafruit to help with setting colors, diming.
    */
    // Calculate 50% dimmed version of a color (used by ScannerUpdate)
    uint32_t DimColor(uint32_t color)
    {
      // Shift R, G and B components one bit to the right
      uint32_t dimColor = Color(Red(color) >> 1, Green(color) >> 1, Blue(color) >> 1);
      return dimColor;
    }

    // Returns the Red component of a 32-bit color
    uint8_t Red(uint32_t color)
    {
      return (color >> 16) & 0xFF;
    }

    // Returns the Green component of a 32-bit colorWheel
    uint8_t Green(uint32_t color)
    {
      return (color >> 8) & 0xFF;
    }

    // Returns the Blue component of a 32-bit color
    uint8_t Blue(uint32_t color)
    {
      return color & 0xFF;
    }

    // Input a value 0 to 255 to get a color value.
    // The colours are a transition r - g - b - back to r.
    uint32_t Wheel(byte WheelPos)
    {
      WheelPos = 255 - WheelPos;
      if (WheelPos < 85)
      {
        return Color(255 - WheelPos * 3, 0, WheelPos * 3);
      }
      else if (WheelPos < 170)
      {
        WheelPos -= 85;
        return Color(0, WheelPos * 3, 255 - WheelPos * 3);
      }
      else
      {
        WheelPos -= 170;
        return Color(WheelPos * 3, 255 - WheelPos * 3, 0);
      }
    }

    /*
       This is a fading function that is used to help with the cyclotron fading and power up.

       Its sligntly modified to help fade only selected LED's that are called.
    */
    void fade(byte redStartValue, byte redEndValue, byte greenStartValue, byte greenEndValue, byte blueStartValue, byte blueEndValue, int totalSteps, int startLED, int endLED)
    {
      static float redIncrement, greenIncrement, blueIncrement;
      static float red, green, blue;
      static bool fadeUp = false;

      if (fadeStep == 0) // first step is to initialise the initial colour and increments
      {
        red = redStartValue;
        green = greenStartValue;
        blue = blueStartValue;
        fadeUp = false;

        redIncrement = (float)(redEndValue - redStartValue) / (float)totalSteps;
        greenIncrement = (float)(greenEndValue - greenStartValue) / (float)totalSteps;
        blueIncrement = (float)(blueEndValue - blueStartValue) / (float)totalSteps;
        fadeStep = 1; // next time the function is called start the fade

      }
      else  // all other steps make a new colour and display it
      {
        // make new colour
        red += redIncrement;
        green +=  greenIncrement;
        blue += blueIncrement;

        // set up the pixel buffer

        for (byte i = startLED; i <= endLED; i++)
        {
          //Serial.println((byte)red);
          setPixelColor(i, Color((byte)red, (byte)green, (byte)blue));
        }

        // go on to next step
        fadeStep += 1;

        // finished fade
        if (fadeStep >= totalSteps)
        {
          fadeComplete = true;
          if ((byte)red > 0 && (byte)red < 50)
          {
            for (byte i = startLED; i <= endLED; i++)
            {
              //Serial.println((byte)red);
              setPixelColor(i, 0);
            }
          }
          if ((byte)green > 0 && (byte)green < 50)
          {
            for (byte i = startLED; i <= endLED; i++)
            {
              //Serial.println((byte)red);
              setPixelColor(i, 0);
            }
          }
          if ((byte)blue > 0 && (byte)blue < 50)
          {
            for (byte i = startLED; i <= endLED; i++)
            {
              //Serial.println((byte)red);
              setPixelColor(i, 0);
            }
          }
          if (fadeUp) // finished fade up and back
          {
            fadeStep = 0;

            return; // so next call recalabrates the increments
          }

          // now fade back
          fadeUp = true;
          redIncrement = -redIncrement;
          greenIncrement = -greenIncrement;
          blueIncrement = -blueIncrement;
          fadeStep = 1; // don't calculate the increments again but start at first change
        }
      }
    }

    // Quick routine to change the speed of the cyclotron for the Afterlife Mode.
    void AL_Fire(bool IsFire)
    {
      if (IsFire == true) {
        AfterLifeFiring = true;
      }
      else
      {
        AfterLifeFiring = false;
      }
    }


    void circring()
    {
      for (uint8_t i = 0; i < NUM_LEDS; i++) {                                                               // We can't do a fill_solid as we need to use a modulus operator to wrap around the strand.
        setPixelColor(i, Color(0, 0, 0));
      }
      if (AfterLifeFiring == false)
      {
         mytime = (millis() / 3) % NUM_LEDS;
      }
      else
      {
        mytime = (millis() / 2) % NUM_LEDS;
      }
      uint8_t mylen = beatsin8(15, 3, NUM_LEDS / 4);

      for (uint8_t i = 0; i < mylen; i++) {                                                               // We can't do a fill_solid as we need to use a modulus operator to wrap around the strand.
        setPixelColor(((mytime + i) % NUM_LEDS), Color(255, 0, 0));
      }
    }

    /* Upgraded Frozen Empire Heavy Molten Gold Drag & Drip Engine */
    void circring_fe() { 
        // FIXED TIMING GOVERNOR: Prevents the master clock from running too fast!
        // Forces a rock-solid 45ms step delay so your eyes can see the liquid movement.
        static unsigned long lastFeStepClock = 0;
        if (millis() - lastFeStepClock >= 45) {
            lastFeStepClock = millis();
            IncrementC(); // Steps the clockwise index forward at a smooth, visible pace
        }

        // 1. Wipe the 40-LED cyclotron frame completely dark before drawing this frame pass
        for (uint8_t i = 0; i < NUM_LEDS; i++) { 
            setPixelColor(i, 0x000000); 
        } 
        
        // 2. Drag a heavy 24-LED tail across exactly 60% of your 40-LED ring!
        uint8_t mylen = 24; 
        
        for (uint8_t i = 0; i < mylen; i++) { 
            int temp = IndexC - i; 
            if (temp < 0) { 
                temp = CyclotronLEDs + temp; // Clean wrap around your ring edge variable
            } 
            
            // --- HIGH-PRECISION VOLTAGE-SHIELDED GRADIENT SYSTEM ---
            // Lowering the raw green thresholds prevents the chip color drift,
            // stripping the flat white tint to push saturated metallic liquid physics!
            if (i < 4) {
                // LEAD CORE HEAD: Ultra-Saturated Pure Blinding Gold Core
                setPixelColor(temp, 0xE1A000); 
            } 
            else if (i >= 4 && i < 12) {
                // UPPER TAIL WAKE: Dense Burnished Heavy Metallic Brass
                setPixelColor(temp, 0xA55A00); 
            } 
            else if (i >= 12 && i < 18) {
                // LOWER DECAY SMOKE: Deep Molten Red-Copper Lava Glow
                setPixelColor(temp, 0x5F1A00); 
            } 
            else {
                // REAR COLD EDGE: Dim Flickering Amber Charcoal Trails
                setPixelColor(temp, 0x1E0500); 
            }
            
            // --- RANDOM LIQUID PARTICLES CHANCE DRIP SYSTEM ---
            // When processing the absolute trailing edge, we use your hardware timer 
            // to aggressively slice random pixels to total darkness. This tears open 
            // shifting gabs in the rear tail, creating a beautiful dripping effect as it spins!
            if (i == mylen - 1) { 
                uint8_t dynamicSeed = millis() & 15; // Fast low-overhead hardware register mask
                int rand1 = temp + (dynamicSeed & 3);
                int rand2 = temp + ((dynamicSeed >> 2) & 3) + 4;
                int rand3 = temp + (dynamicSeed >> 1) + 10;
                
                if (rand1 >= CyclotronLEDCount) { rand1 = rand1 - CyclotronLEDCount; } 
                if (rand2 >= CyclotronLEDCount) { rand2 = rand2 - CyclotronLEDCount; } 
                if (rand3 >= CyclotronLEDCount) { rand3 = rand3 - CyclotronLEDCount; } 
                
                // Forcefully drop liquid brass clusters out behind the wake
                setPixelColor(rand1, 0x000000); 
                setPixelColor(rand2, 0x000000); 
                setPixelColor(rand3, 0x000000); 
            } 
        } // Closes your 24-LED dragging trail loop
        
        show();
    }
}; // <--- CLASS MATRIX SECURED: This semicolon physically shuts your class blueprint walls!

// =========================================================================
// --- MASTER CLASS LINKED INCREMENT MODULES ---
// =========================================================================

/* Increment the cyclotron state (4 states, called after every interval) */ 
void NeoPatterns::IncrementC() { 
    if (ActivePattern1 == CYCLOTRON) { 
        if (CyclotronLEDArray[IndexC] == 1) { 
            IndexCLEDArray++; 
        } 
        IndexC++; 
        if (IndexC >= TotalStepsC) { 
            IndexC = 0; 
            IndexCLEDArray = 0; 
            if (OnCompleteC != NULL) { 
                OnCompleteC(); // call the completion callback 
            } 
        } 
    } 
} 

/* Increment the Powercell LED state */ 
void NeoPatterns::IncrementPC() { 
    if (ActivePattern2 != POWERDOWNPACK) // *** dont continue if in the powerdown state *** 
    { 
        if (Direction == FORWARD) { 
            IndexPC++; 
            if (IndexPC >= TotalStepsPC) { 
                IndexPC = CyclotronLEDCount; // *** Reset the index (After the Cyclotron LEDs) *** 
                if (OnCompletePC != NULL) { 
                    OnCompletePC(); // call the completion callback 
                } 
            } 
        } 
        else // Direction == REVERSE 
        { 
            --IndexPC; 
            if (ActivePattern2 == POWERCELL_BOOT) { 
                if (IndexPC - PCSegIndex < CyclotronLEDCount) { 
                    IndexPC = TotalStepsPC - 1; // *** If the powercell index reaches the cyclotron index, reset back to the top 
                    PCSegIndex++; // -1 to account for the zero position 
                    if (PCSegIndex == 15) { 
                        if (OnCompletePC != NULL) { 
                            OnCompletePC(); // call the completion callback 
                        } 
                    } 
                } 
            } 
            if (IndexPC <= 0) { 
                IndexPC = TotalStepsPC - 1; 
                if (OnCompletePC != NULL) { 
                    ActivePattern1 = NONE; 
                    ActivePattern2 = NONE; 
                    OnCompletePC(); // call the completion callback 
                } 
            } 
        } 
    } 
    else { 
        /* This would be normally called during a power down but the segment system is not used */ 
        IndexPC++; 
        if (IndexPC >= TotalStepsPC) { 
            IndexPC = 0; 
            if (OnCompletePC != NULL) { 
                OnCompletePC(); // call the completion callback 
            } 
        } 
    } 
}

