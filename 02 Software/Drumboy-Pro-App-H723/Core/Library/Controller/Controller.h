#ifndef __CONTROLLER_H
#define __CONTROLLER_H

#include <cctype>

#include "Dac.h"
#include "Global.h"
#include "Lcd.h"
#include "SampleFormat.h"
#include "Visuals.h"
#include "crash_log.h"
#include "fatfs.h"
#include "main.h"
#include "sdmmc.h"
#include "stm32h7xx_hal.h"
#include "string.h"

// clang-format off

/* Memory Allocation In D1 Ram ----------------------------------- */

extern uint32_t i2s_rxBuffer[I2S_TOTAL_BUFFER_SIZE];
extern uint32_t i2s_txBuffer[I2S_TOTAL_BUFFER_SIZE];

/* Memory Allocation In D3 Ram ----------------------------------- */

extern __attribute__((section(".RAM_D3"))) uint8_t i2c3_rxData[2];
extern __attribute__((section(".RAM_D3"))) uint8_t i2c3_txData[2];
extern __attribute__((section(".RAM_D3"))) uint8_t i2c4_rxData[2];
extern __attribute__((section(".RAM_D3"))) uint8_t i2c4_txData[2];

/* Memory Allocation In DTCM ------------------------------------- */

// VISUALS mode: what the audio ISR captures for the visuals (ControllerVisual.cpp).
extern vis::Tap visTap;

/* Sync And Midi Buffers ----------------------------------------- */

extern "C" uint8_t midiRxData;

/* Peripheral Handles -------------------------------------------- */

extern "C" UART_HandleTypeDef huart1;                                   // Midi-rx
extern "C" UART_HandleTypeDef huart6;                                   // Midi-tx

/* Timer Handles ------------------------------------------------- */

extern "C" TIM_HandleTypeDef htim4;                                     // Midi clock timer
extern "C" TIM_HandleTypeDef htim5;                                     // Transition timer
extern "C" TIM_HandleTypeDef htim6;                                     // System preset timer
extern "C" TIM_HandleTypeDef htim7;                                     // Encoder preset timer
extern "C" TIM_HandleTypeDef htim8;                                     // Eq timer
extern "C" TIM_HandleTypeDef htim12;                                    // Up long press timer
extern "C" TIM_HandleTypeDef htim13;                                    // Down long press timer
extern "C" TIM_HandleTypeDef htim14;                                    // Key long press timer
extern "C" TIM_HandleTypeDef htim15;                                    // Play timer
extern "C" TIM_HandleTypeDef htim16;                                    // Text timer
extern "C" TIM_HandleTypeDef htim17;                                    // Sd check timer
extern "C" TIM_HandleTypeDef htim23;                                    // Beat sync timer
extern "C" TIM_HandleTypeDef htim24;                                    // Limit alert timer

namespace panel {
struct View;
struct FlowView;
}

class Controller {
   private:
    /* Core System Modules --------------------------------------- */

    Io io;                                                              // Hardware I/O abstraction (Sync, MIDI etc.)
    Mixer mixer;                                                        // Master mixer for volume and routing
    Rhythm rhythm;                                                      // Rhythm configuration (BPM, Time Signature)
    Metronome metronome;                                                // Metronome timing and sound generator
    Lpf lpf[kLpfLibrarySize];                                           // Master Low-Pass Filters for anti-aliasing/tone
    Eq eq;                                                              // Global Equalizer
    Filter filter[kFilterLibrarySize];                                  // Multimode filters for instrument layers
    Effect effect[kEffectLibrarySize];                                  // Multi-effects (Delay, Chorus, etc.)
    Reverb reverb;                                                      // Global Reverb engine

    /* Preset Data Buffers --------------------------------------- */

    char dataSystemPreset[kSystemPresetDataSize];                       // Buffer for global system settings
    char dataEncoderGlobalPreset[kEncoderGlobalPresetDataSize];         // Shared encoder mappings
    char dataEncoderLocalPreset[kEncoderLocalPresetDataSize];           // Context-specific encoder values

    /* Libraries & Data Structures ------------------------------- */

    Lfo lfoLibrary[kLfoLibrarySize];                                    // Collection of all LFO configurations
    Layer layerLibrary[kLayerLibrarySize];                              // Collection of all instrument layers (Drum kits/Synths)

    /* Clipboard / Buffered Operations --------------------------- */

    LfoCopy lfoCopy;                                                    // Temporary storage for LFO copy/paste
    LayerInstCopy layerInstCopy;                                        // Temporary storage for Instrument settings
    LayerSongCopy layerSongCopy;                                        // Temporary storage for Sequencer patterns

    /* Real-Time Playback Data ----------------------------------- */

    MetroPlayData metroPlayData;                                        // Current state of metronome playback
    LfoPlayData lfoPlayData[10];                                        // Real-time phase/value for active LFOs
    LayerPlayData layerPlayData[10];                                    // Sample playback state for instrument layers

    SampleSector sampleSectorLibrary[kSampleSectorLibrarySize];         // SD Card sample indexing
    uint8_t sdReadFailCount = 0;                                        // Consecutive sample-load read failures; triggers SD remount at 3

    volatile uint32_t i2sOvrCount = 0;                                  // I2S3 rx overruns; nonzero means word alignment may have shifted
    volatile uint32_t i2sUdrCount = 0;                                  // I2S3 tx underruns; nonzero means the audio isr missed its deadline

    // Audio CPU meter (IO menu knobs 5-6). processAudioBlock() times itself with the DWT cycle
    // counter against the real time between two blocks; values are per mille of that budget.
    uint32_t cpuLastStart = 0;
    uint32_t cpuBusyAcc = 0;
    uint32_t cpuPeriodAcc = 0;
    uint16_t cpuBlockCount = 0;
    volatile uint16_t cpuLoadPermille = 0;   // average over the last ~93 ms (128 blocks)
    volatile uint16_t cpuPeakPermille = 0;   // highest single block since boot / last reset
    uint32_t cpuDisplayTick = 0;
    uint16_t cpuShownLoad = 0xFFFF;
    uint16_t cpuShownPeak = 0xFFFF;

    /* Audio Buffers (I2s Block Processing) ---------------------- */

    float audioReceive[I2S_BLOCK_SIZE];                                 // Incoming audio from Line-In
    float audioMetronome[I2S_BLOCK_SIZE];                               // Metronome click buffer
    float audioLayer[kLayerLibrarySize][I2S_BLOCK_SIZE];                // Individual layer audio buffers

    float audioEq[I2S_BLOCK_SIZE];                                      // Post-EQ audio buffer
    float audioFilter[kFilterLibrarySize][I2S_BLOCK_SIZE];              // Post-Filter audio buffers
    float audioEffect[kEffectLibrarySize][I2S_BLOCK_SIZE];              // Post-Effect audio buffers
    float audioReverb_L[I2S_BLOCK_SIZE];                                // Reverb Left channel
    float audioReverb_R[I2S_BLOCK_SIZE];                                // Reverb Right channel
    float audioSend_L[I2S_BLOCK_SIZE];                                  // Final Master Left buffer
    float audioSend_R[I2S_BLOCK_SIZE];                                  // Final Master Right buffer
    float audioPeak_L;                                                  // Peak meter value for Left channel
    float audioPeak_R;                                                  // Peak meter value for Right channel

    /* Navigation & Selection State ------------------------------ */

    int8_t selectedLayerNum;                                            // Currently focused instrument layer
    int8_t selectedBeatNum;                                             // Currently focused sequencer step
    int8_t selectedLfoNum;                                              // Currently focused LFO
    uint8_t activeEncoderBank;                                          // Current mapping for rotary encoders
    uint8_t activeSongBank;                                             // Currently playing pattern bank
    uint8_t targetSongBank;                                             // Bank queued for next transition

    bool bankShiftFlag;                                                 // Indicates bank switch is pending
    bool bankActionFlag;                                                // Trigger for bank transition logic

    /* Menu & UI State ------------------------------------------- */

    Menu menu;                                                          // Current active menu
    Menu preMenu;                                                       // Previous menu for "Back" functionality
    int8_t menuTab;                                                     // Current horizontal tab index
    int8_t preMenuTab;                                                  // Previous tab index

    /* Pattern Recording Presets --------------------------------- */

    int8_t preBeatFillType;                                             
    int8_t preBeatFillPattern;
    int8_t preBeatFillTime;
    int8_t preBeatFillLevel;

    /* Sd Card & Filesystem -------------------------------------- */

    bool sdInsertCheck;                                                 // Hardware detection of SD card presence
    bool loadAction;                                                    // Flag to trigger file loading
    bool saveAction;                                                    // Flag to trigger file saving
    uint16_t fileLibrarySize;                                           // Total projects found on SD
    uint16_t drumkitLibrarySize;                                        // Total drum kits found on SD
    uint16_t instLibrarySize;                                           // Total instruments found on SD
    uint16_t sampleLibrarySize[kInstLibraryMaxSize];                    // Sample count per instrument folder
    uint32_t totalSampleLibrarySize;

    /* Sequencer Timing & Intervals ------------------------------ */

    uint16_t songInterval;                                              // Total samples in the full loop
    uint16_t barInterval;                                               // Total samples in one bar
    volatile uint16_t swingGridTicks = 200;                             // v2.11 SWING (Swing.h), read by the sequencer interrupt
    volatile uint16_t swingOffsetTicks = 0;                             // 0 = straight
    uint16_t measureInterval;                                           // Total samples in one measure (beat)
    uint16_t playInterval;                                              // Current sample position in the loop
    uint16_t stopInterval;                                              // Target position for planned stop
    uint16_t resetInterval;                                             // Target position for planned reset

    bool stopFlag;                                                      // Request to stop transport on next boundary
    bool resetFlag;                                                     // Request to reset transport on next boundary

    /* Alerts & Overlays ----------------------------------------- */

    bool alertFlag;                                                     // True if a confirmation dialog is active
    AlertType alertType;                                                // Type of alert (Save?, Overwrite?, etc.)

    /* UI Icons -------------------------------------------------- */

    Icon resetIcon;
    Icon playIcon;
    Icon stopIcon;
    Icon recordIcon;
    bool resetPlayFlag;

    FileStatus fileStatus;                                              // Current operation status of project files
    FileStatus drumkitStatus;                                           // Current operation status of drum kits

    TriggerMode triggerMode;                                            // Quantization setting
    bool playActive;                                                    // Transport status: Playing
    bool recordActive;                                                  // Transport status: Recording
    bool precountPendingBeat[kLayerLibrarySize];                        // Layer hits during precount, committed to interval 0 when playback starts
    bool playArmed;                                                     // Slave mode: waiting for master START to play
    bool recordArmed;                                                   // Slave mode: waiting for master START to record
    bool ignoreNextMidiStopAfterSpecialCmd;

    uint32_t playTimerPeriod;                                           // Calculated period for hardware Play Timer
    uint32_t measureTimerPeriod;                                        // Calculated period for hardware Measure Pulse

    uint32_t midiClockPeriod;                                           // Calculated period for Midi Clock Timer

    /* UI Visuals ------------------------------------------------ */

    uint16_t playX;                                                     // Horizontal pixel position of the playhead
    float playXRatio;                                                   // Normalized 0.0-1.0 position of the playhead
    RGB16Color playColor;                                               // Color of the UI playhead

    /* Action Flags (Handled In Update Loop) --------------------- */   // Logic: 'KeyFlag' detects button hold; 'ActionFlag' executes the logic

    bool lfoCopyKeyFlag, lfoCopyActionFlag;
    bool lfoPasteKeyFlag, lfoPasteActionFlag;
    bool lfoResetKeyFlag, lfoResetActionFlag;
    bool layerInstCopyKeyFlag, layerInstCopyActionFlag;
    bool layerInstPasteKeyFlag, layerInstPasteActionFlag;
    bool layerInstResetKeyFlag, layerInstResetActionFlag;
    bool layerSongCopyKeyFlag, layerSongCopyActionFlag;
    bool layerSongPasteKeyFlag, layerSongPasteActionFlag;
    bool layerSongResetKeyFlag, layerSongResetActionFlag;

    bool layerBeatKeyFlag;
    volatile bool layerSongAddPending;  // ADD pressed in Layer Song; inserts one beat on release unless used as shift / long press (cleared from the long-key ISR)

    // Sample preview (Layer Inst menu audition). Settings live in the Metronome menu and are
    // saved in the system preset; streaming state is main-loop only, previewPlay is shared
    // with the audio ISR.
    bool previewActive = kInitialPreviewActive;
    uint8_t previewLevel = kInitialPreviewLevel;
    PreviewPlayData previewPlay;
    bool previewRequestPending = false;
    uint32_t previewRequestTick = 0;
    int8_t previewRequestLayer = -1;
    int8_t previewLayer = -1;
    bool previewIndicator = false;
    char previewFileName[(kFileNameSize * 2) + 10] = {};
    uint32_t previewDataStart = 0;    // file offset of the PCM data
    uint32_t previewBytesTotal = 0;   // PCM bytes to read
    uint32_t previewBytesRead = 0;
    uint32_t previewOutCount = 0;     // samples written to RAM_PREVIEW_ADDRESS
    sampleformat::Plan previewPlan = {};

    // Layer Song EUCLID page (page 1 of LAYER_SONG_MENU; S + layer toggles). Every knob turn
    // regenerates the bank from euclidBase, the layer's beats captured when the page opened,
    // so results never accumulate and CLEAR restores the base.
    uint8_t layerSongPage = 0;
    EuclidSettings euclidSettings;
    BeatSnapshot euclidBase[kBeatLibrarySize];
    uint8_t euclidBaseCount = 0;
    int8_t euclidBaseLayer = -1;
    int8_t euclidBaseBank = -1;
    bool euclidTruncated = false;
    bool euclidPattern[kMaxEuclidSteps] = {};
    int16_t euclidPlayStep = -1;

    // Layer Song NOTE page (page 2 of LAYER_SONG_MENU). noteBase holds the bank's notes from
    // when the page opened, so CLEAR can undo; noteTransposeTotal is what TRANSPOSE shows.
    int8_t noteBase[kBeatLibrarySize] = {};
    uint16_t noteBaseStart[kBeatLibrarySize] = {};  // restored by position, so a moved beat cannot take another's note
    uint8_t noteBaseCount = 0;
    int8_t noteBaseLayer = -1;
    int8_t noteBaseBank = -1;
    int8_t noteTransposeTotal = 0;
    int8_t noteKeysOctave = 0;                // pads as a scale keyboard: octave of pad 1 (UP/DOWN)
    bool noteMelodyKeyFlag = false;           // ADD held on the NOTE page (long-key timer running)
    volatile bool noteMelodyActionFlag = false;  // (unused since v1.13: the melody is rolled on ADD release)
    volatile bool noteMelodyLongFlag = false;    // long-key ISR: ADD was held long (new melody on release)
    int8_t precountPendingNote[kLayerLibrarySize] = {};       // note of a keyboard hit during precount
    bool precountPendingHasNote[kLayerLibrarySize] = {};

    // MIDI out for TONE layers: the note of the beat that is starting (written where the beat
    // is triggered) and the note currently held on the MIDI output (0xFF = none), so the right
    // Note Off is sent before the next note.
    volatile uint8_t toneMidiNote[kLayerLibrarySize] = {};
    volatile bool toneMidiLegato[kLayerLibrarySize] = {};  // SLIDE: send the new Note On before the old Note Off

    // SYNTH voices (one per layer), rendered by processAudioLayer() in the audio ISR. A trigger
    // (sequencer ISR, pad or knob in the main loop) fills synthPending under a critical section
    // and sets synthPendingFlag; the audio ISR starts the voice at the next block.
    synth::Voice synthVoice[kLayerLibrarySize];
    synth::NoteOn synthPending[kLayerLibrarySize];
    volatile bool synthPendingFlag[kLayerLibrarySize] = {};
    uint8_t toneMidiSounding[kLayerLibrarySize] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

    // Song mode (Rhythm menu knobs 5-8). The chain is project data (saved in the .rwf file);
    // position/running flags are shared with the sequencer ISR (interruptPlay), which advances
    // the chain at every loop end.
    songchain::Chain songChain = songchain::defaultChain();
    songchain::Position songPosition;
    volatile bool songChainRunning = false;       // chain drives the banks while playing
    volatile bool songChainPendingStart = false;  // SONG turned on mid-song: start at the next loop end
    volatile bool songChainDisplayFlag = false;   // ISR -> main loop: redraw the SONG field
    uint8_t songEditStep = 0;
    // v2.03: scale steps added to every TONE / SYNTH note while the chain plays a transposed step.
    int8_t song_transposeNow() const { return songchain::currentTranspose(songChain, songPosition, songChainRunning); }
    bool layerFillCopyKeyFlag;
    bool layerFillPasteKeyFlag;

    bool rhythmUnlockKeyFlag, rhythmUnlockActionFlag;
    bool rhythmLockKeyFlag, rhythmLockActionFlag;

    /* Mixer & Amplifier Flags ----------------------------------- */

    bool masterUnmuteKeyFlag, masterUnmuteActionFlag;
    bool masterMuteKeyFlag, masterMuteActionFlag;
    bool hpMuteKeyFlag, hpMuteActionFlag;
    bool hpUnmuteKeyFlag, hpUnmuteActionFlag;
    bool loMuteKeyFlag, loMuteActionFlag;
    bool loUnmuteKeyFlag, loUnmuteActionFlag;
    bool liMuteKeyFlag, liMuteActionFlag;
    bool liUnmuteKeyFlag, liUnmuteActionFlag;

    /* Ui & Notification Flags ----------------------------------- */

    bool textCopyFlag, textPasteFlag, textClearFlag, textArmedFlag;
    bool limitAlertShowFlag, limitAlertClearFlag, limitAlertActive;
    volatile bool sdRemovedFlag = false;  // v2.09: SD-detect ISR -> main loop: the card was pulled out
    bool limitLayerFlag[kLayerLibrarySize];

    bool systemPresetSaveFlag, systemPresetSaveActive;
    bool encoderPresetSaveFlag, encoderPresetSaveActive;

    FillCopyData fillCopy;              

    int8_t fileMenuCounter;           
    int8_t drumkitMenuCounter;

    /* Transition & Animation Flags ------------------------------ */

    uint8_t transitionShowFlag;
    bool transitionClearFlag;
    bool transitionShowMenu, transitionClearMenu;
    bool transitionShowEncoder[kEncoderSize], transitionClearEncoder[kEncoderSize];

    uint8_t layerBeatKeyStage;
    volatile int8_t layerBeatGenerateType = -1;  // v2.09: long-key ISR -> main loop: run layerSong_generateBeat(type), -1 = none

    /* Input Engine Status --------------------------------------- */

    bool keyboardActive;                                                // Gate for processing button presses
    bool encoderActive;                                                 // Gate for processing rotary rotations
    bool encoderFastMode;                                               // High-speed increment modifier
    bool encoderSlowMode;                                               // Fine-tuning increment modifier
    bool upDownKeyLongActive;                                           // Enables long-press repeat behavior

    /* Led Output State ------------------------------------------ */

    bool ledEqPlayMode;                                                 // LED bars act as visualizer
    bool ledLayerPlayMode;                                              // LED pads act as beat indicators
    bool ledEqReadFlag[2], ledEqDrawFlag[2];                            // Peak data exchange flags
    float ledEqReadData[2];                                             // Raw peak values from DSP
    uint16_t ledEqDrawData[2];                                          // Calculated bitmask for I2C LED expanders
    bool ledLayerSelectFlag;                                            // Highlight selected layer on pads
    uint16_t ledLayerSelectData;
    bool ledLayerPlayFlag;                                              // Flash current layer trigger
    uint16_t ledLayerPlayData;

    float ledEqCurrentLevel[2];                                         // Internal smoothing for LED meters
    uint16_t ledEqLastSentData[2];                                      // Previous I2C value (to avoid redundant writes)
    uint8_t ledEqPriorityChannel;                                       // Used for multi-meter balancing

    /* Miscellaneous --------------------------------------------- */

    bool animation;                                                     // Toggle for UI animations
    bool textShow;                                                      // Toggle for descriptive text overlays
    bool sampleFadeOut;                                                 // Triggers volume ramp down on stop
    uint16_t counterA = 0;                                              // General purpose debug counters
    uint16_t counterB = 0;

   public:
    /* Lifecycle ------------------------------------------------- */

    Controller();                                                       // Constructor: Initializes internal variables to zero/default
    ~Controller();                                                      // Destructor: Handles cleanup of dynamic memory or peripherals

    /* Hardware Peripherals -------------------------------------- */

    Lcd lcd;                                                            // Main graphical display controller
    Dac dac;                                                            // High-fidelity audio output interface
    Sd  sd;                                                             // SD card filesystem manager

    /* Input Hardware -------------------------------------------- */

    Keyboard keyboard;                                                  // Button matrix handler (Layers, Left, Right keypads)

    Encoder encoder[kEncoderSize];                                      // Physical rotary encoder instances
    EncoderFunc encoderGlobalFunction[kEncoderBankSize][kEncoderSize] = {};

    uint16_t encCounter;                                                // Global counter for tracking aggregate encoder activity

    /* Visual Output Hardware ------------------------------------ */

    Led ledEqLeft;                                                      // Left-channel LED VU/EQ meter
    Led ledEqRight;                                                     // Right-channel LED VU/EQ meter
    Led ledLayer;                                                       // Multi-color performance pad indicators

    /* State Accessors (Getters) --------------------------------- */

    Io     getIo()    { return io; }                                    // Get MIDI/Sync state
    Mixer  getMixer() { return mixer; }                                 // Get Master audio levels
    Menu   getMenu()  { return menu; }                                  // Get currently active UI screen

    TestMode testMode;                                                  // Current hardware diagnostic sub-mode

    /* Main Functions -------------------------------------------- */

    void initialize();
    void update();
    void test();

    /* Preset Functions ------------------------------------------ */

    void loadSystemPreset();
    void saveSystemPreset();

    void loadEncoderPreset();
    void saveEncoderPreset();

    /* Sync Functions -------------------------------------------- */

    bool enqueueMidiTx(const uint8_t* data, uint8_t len);
    void serviceMidiTx();
    void receiveMidiCommand();

    /* Song Functions -------------------------------------------- */

    void calculateSongInterval();
    uint16_t calculateTriggerInterval();
    void adjustMeasureBarTiming();
    void updatePlayTimerPeriod();

    /* Keyboard Functions ---------------------------------------- */

    void keyboard_initialize();
    void keyboard_read();
    void keyboard_action();
    void keyboard_test();

    void keyboard_enable();
    void keyboard_disable();

    void keyboard_upLong();
    void keyboard_downLong();

    void keyboard_resetI2C();

    /* Encoder Functions ----------------------------------------- */

    void encoder_initialize();
    void encoder_read();
    void encoder_action();
    void encoder_update();
    void encoder_test();

    void encoder_enable();
    void encoder_disable();

    void encoder_selectBank(uint8_t bankNum_);
    void encoder_setGlobalFunction(uint8_t bankNum_, uint8_t encoderNum_, EncoderFunc function_);

    void encoder_incValue(uint8_t encoderNum_);
    void encoder_decValue(uint8_t encoderNum_);

    /* Led Functions --------------------------------------------- */

    void led_initialize(bool animate_);
    void led_action();

    /* Timer Functions ------------------------------------------- */

    void startMidiClockTimer() { HAL_TIM_Base_Start_IT(&htim4); }
    void stopMidiClockTimer() { HAL_TIM_Base_Stop_IT(&htim4); }
    void startTransitionTimer() { HAL_TIM_Base_Start_IT(&htim5); }
    void stopTransitionTimer() {
        HAL_TIM_Base_Stop_IT(&htim5);
        __HAL_TIM_SET_COUNTER(&htim5, 0);
    }
    void startSystemPresetTimer() { HAL_TIM_Base_Start_IT(&htim6); }
    void stopSystemPresetTimer() {
        HAL_TIM_Base_Stop_IT(&htim6);
        __HAL_TIM_SET_COUNTER(&htim6, 0);
    }
    void startEncoderPresetTimer() { HAL_TIM_Base_Start_IT(&htim7); }
    void stopEncoderPresetTimer() {
        HAL_TIM_Base_Stop_IT(&htim7);
        __HAL_TIM_SET_COUNTER(&htim7, 0);
    }
    void startEqTimer() { HAL_TIM_Base_Start_IT(&htim8); }
    void stopEqTimer() {
        HAL_TIM_Base_Stop_IT(&htim8);
        __HAL_TIM_SET_COUNTER(&htim8, 0);
    }
    void startUpKeyTimer() { HAL_TIM_Base_Start_IT(&htim12); }
    void stopUpKeyTimer() {
        HAL_TIM_Base_Stop_IT(&htim12);
        __HAL_TIM_SET_COUNTER(&htim12, 0);
    }
    void startDownKeyTimer() { HAL_TIM_Base_Start_IT(&htim13); }
    void stopDownKeyTimer() {
        HAL_TIM_Base_Stop_IT(&htim13);
        __HAL_TIM_SET_COUNTER(&htim13, 0);
    }
    void startLongKeyTimer() { HAL_TIM_Base_Start_IT(&htim14); }
    void stopLongKeyTimer() {
        HAL_TIM_Base_Stop_IT(&htim14);
        __HAL_TIM_SET_COUNTER(&htim14, 0);
    }
    void startPlayTimer() { HAL_TIM_Base_Start_IT(&htim15); }
    void stopPlayTimer() { HAL_TIM_Base_Stop_IT(&htim15); }
    void startTextTimer() { HAL_TIM_Base_Start_IT(&htim16); }
    void stopTextTimer() {
        HAL_TIM_Base_Stop_IT(&htim16);
        __HAL_TIM_SET_COUNTER(&htim16, 0);
    }
    void startSdTimer() { HAL_TIM_Base_Start_IT(&htim17); }
    void stopSdTimer() {
        HAL_TIM_Base_Stop_IT(&htim17);
        __HAL_TIM_SET_COUNTER(&htim17, 0);
    }
    void startBeatSyncTimer() { HAL_TIM_Base_Start_IT(&htim23); }
    void stopBeatSyncTimer() {
        HAL_TIM_Base_Stop_IT(&htim23);
        __HAL_TIM_SET_COUNTER(&htim23, 0);
    }
    void startLimitAlertTimer() { HAL_TIM_Base_Start_IT(&htim24); }
    void stopLimitAlertTimer() {
        HAL_TIM_Base_Stop_IT(&htim24);
        __HAL_TIM_SET_COUNTER(&htim24, 0);
    }

    /* Dac Functions --------------------------------------------- */

    void dac_initialize();

    /* Sd Functions ---------------------------------------------- */

    SdResult sd_initialize();
    SdResult sd_reinitialize();
    SdResult sd_detect();
    SdResult sd_mount();
    SdResult sd_unmount();
    SdResult sd_getLabel();
    SdResult sd_setLabel();
    SdResult sd_getSpace();
    SdResult sd_checkFileExist(const char* fileAddress);
    SdResult sd_checkFolderExist(const char* folderAddress);
    SdResult sd_loadImage(char* fileAddress, uint32_t paletteAddress, uint32_t dataAddress, uint16_t paletteSize, uint16_t width, uint16_t height, RGBMode mode);
    void sd_getLibraries();
    SdResult sd_getFileLibrary();
    SdResult sd_getDrumkitLibrary();
    void sd_getInstLibrary();
    void sd_getSampleLibrary();
    SdResult sd_checkFile(uint8_t fileNum_);
    SdResult sd_loadFile(uint8_t fileNum_);
    SdResult sd_saveFile(uint8_t fileNum_);
    SdResult sd_clearFile(uint8_t fileNum_);
    SdResult sd_checkDrumkit(uint8_t kitNum_);
    SdResult sd_loadDrumkit(uint8_t kitNum_);
    SdResult sd_saveDrumkit(uint8_t kitNum_);
    SdResult sd_clearDrumkit(uint8_t kitNum_);
    SdResult sd_checkSamplesInUse();
    FRESULT sd_createDirectory(const char* path);
    FRESULT sd_deleteDirectory(const char* path);
    void sd_debug(const char* msg, FRESULT res);
    FRESULT sd_write(const void* buffer, UINT size);  // f_write on sd.file; short write is an error
    FRESULT sd_read(void* buffer, UINT size);         // f_read on sd.file; short read is an error

    static inline int compareWords(const void* str1, const void* str2) { return strcmp(*(char**)str1, *(char**)str2); }
    static inline void sortWords(char* words[], int count) { qsort(words, count, sizeof(words[0]), compareWords); }

    /* Sdram Functions ------------------------------------------- */

    void sdram_fadeOutAudio(uint32_t ramAddress_, uint32_t sampleSize_, uint16_t fadeOutSize_);

    /* Lcd Functions --------------------------------------------- */

    void lcd_initialize();
    void lcd_test(TestMode mode_);
    void lcd_update();
    void lcd_drawLogo(bool animate_);
    void lcd_clearLogo(bool animate_);
    void lcd_drawEdition(bool animate_);
    void lcd_clearEdition();
    void lcd_drawEditionShades(int16_t offset_);
    void lcd_restoreLogoRows(int16_t firstRow_, int16_t lastRow_);
    void lcd_drawPage(bool animate_);
    void lcd_clearPage();
    // Alert functions
    void lcd_drawAlert();
    void lcd_clearAlert();
    // Limit functions
    void lcd_drawLimitAlert();
    // Sd functions
    void lcd_drawSdDataIntro();
    void lcd_drawSdData();
    void lcd_clearSdData();
    void lcd_drawSdAlert(SdResult result_);
    void lcd_clearSdAlert();
    void lcd_drawInitSdAlert(SdResult result_);
    void lcd_clearInitSdAlert();
    // Song functions
    void lcd_drawEncoderBankTab();
    void lcd_drawFooterLabel(const char* text_, uint16_t centerX_, uint16_t y_);
    void lcd_drawSongBankTab(uint8_t bankNum_, bool mode_);
    void lcd_drawSongBankShift();
    // Menu functions
    void lcd_drawMenuIcon(Menu menu_);
    void lcd_drawEncoderBox(uint8_t encoderNum_);
    void lcd_drawFileBox(uint8_t menuTab_, FileStatus status_);
    void lcd_clearMenuTab(uint8_t menuTab_);
    void lcd_clearHeader(uint8_t menuTab_);
    void lcd_clearData(uint8_t menuTab_);
    void lcd_clearEncoderBox(uint8_t encoderNum_);
    void lcd_clearFileBox(uint8_t menuTab_);
    void lcd_clearTextBox(uint8_t menuTab_);
    void lcd_clearSignBox(uint8_t menuTab_);
    void lcd_transitionMenu();
    void lcd_transitionSelect();
    void lcd_setMenuHeaderState(RGB16Color color_);
    void lcd_setMenuDataState(RGB16Color color_);
    void lcd_setMenuNumState(RGB16Color color_);
    void lcd_setMenuTextState(RGB16Color color_);
    void lcd_setMenuSignState(RGB16Color color_);
    void lcd_setLayerTabState(uint8_t layerNum_);
    // Global menu functions
    void lcd_drawGlobalMenu();
    void lcd_drawGlobalMenuFunction(uint8_t encoderNum_);
    void lcd_drawGlobalMenuData(uint8_t encoderNum_);
    void lcd_updateGlobalMenuFunction(EncoderFunc function_);
    void lcd_updateGlobalMenuData(EncoderFunc function_);
    // File menu functions
    void lcd_drawFileMenu();
    void lcd_drawFile_NewData();
    void lcd_drawFile_LoadData();
    void lcd_drawFile_SaveData();
    void lcd_drawFile_ClearData();
    // Drumkit menu functions
    void lcd_drawDrumkitMenu();
    void lcd_drawDrumkit_NewData();
    void lcd_drawDrumkit_LoadData();
    void lcd_drawDrumkit_SaveData();
    void lcd_drawDrumkit_ClearData();
    // Mixer menu functions
    void lcd_drawMixerMenu();
    void lcd_drawMixer_MasterVolumeData();
    void lcd_drawMixer_HpVolumeData();
    void lcd_drawMixer_LoVolumeData();
    void lcd_drawMixer_LiVolumeData();
    void lcd_drawMixer_LiInData();
    void lcd_drawMixer_PanData();
    void lcd_drawMixer_LimiterData();
    void lcd_drawMixer_NormalizeData();
    // Rhythm menu functions
    void lcd_drawRhythmMenu();
    void lcd_drawRhythm_TempoData();
    void lcd_drawRhythm_MeasureData();
    void lcd_drawRhythm_BarData();
    void lcd_drawRhythm_QuantizeData();
    // Metronome menu functions
    void lcd_drawMetroMenu();
    void lcd_drawMetro_ActiveData();
    void lcd_drawMetro_PrecountData();
    void lcd_drawMetro_SampleData();
    void lcd_drawMetro_VolumeData();
    // Io menu functions
    void lcd_drawIoMenu();
    void lcd_drawIo_SyncInData();
    void lcd_drawIo_SyncOutData();
    void lcd_drawIo_SyncInPpqnData();
    void lcd_drawIo_SyncOutPpqnData();
    void lcd_drawIo_MidiInData();
    void lcd_drawIo_MidiOutData();
    // Eq menu functions
    void lcd_drawEqMenu();
    void lcd_drawEq_ActiveData();
    void lcd_drawEq_QData();
    void lcd_drawEq_LowShelfData();
    void lcd_drawEq_HighShelfData();
    void lcd_drawEq_PeakData(uint8_t peakNum_);
    // Filter menu functions
    void lcd_drawFilterMenu(uint8_t filterNum_);
    void lcd_drawFilter_ActiveData(uint8_t filterNum_);
    void lcd_drawFilter_TypeData(uint8_t filterNum_);
    void lcd_drawFilter_SlopeData(uint8_t filterNum_);
    void lcd_drawFilter_FrequencyData(uint8_t filterNum_);
    void lcd_drawFilter_ResonanceData(uint8_t filterNum_);
    void lcd_drawFilter_DriveData(uint8_t filterNum_);
    void lcd_drawFilter_DryData(uint8_t filterNum_);
    void lcd_drawFilter_WetData(uint8_t filterNum_);
    // Effect menu functions
    void lcd_drawEffectMenu(uint8_t effectNum_);
    void lcd_drawEffect_ActiveData(uint8_t effectNum_);
    void lcd_drawEffect_TypeData(uint8_t effectNum_);
    void lcd_drawEffect_AData(uint8_t effectNum_);
    void lcd_drawEffect_BData(uint8_t effectNum_);
    void lcd_drawEffect_CData(uint8_t effectNum_);
    void lcd_drawEffect_DData(uint8_t effectNum_);
    void lcd_drawEffect_EData(uint8_t effectNum_);
    void lcd_drawEffect_FData(uint8_t effectNum_);
    // Reverb menu functions
    void lcd_drawReverbMenu();
    void lcd_drawReverb_ActiveData();
    void lcd_drawReverb_SizeData();
    void lcd_drawReverb_DecayData();
    void lcd_drawReverb_DampingData();
    void lcd_drawReverb_PreDelayData();
    void lcd_drawReverb_SurroundData();
    void lcd_drawReverb_DryData();
    void lcd_drawReverb_WetData();
    // Lfo menu functions
    void lcd_drawLfoMenu(uint8_t lfoNum_);
    void lcd_drawLfo_ActiveData(uint8_t lfoNum_);
    void lcd_drawLfo_TypeData(uint8_t lfoNum_);
    void lcd_drawLfo_GraphData(uint8_t lfoNum_);
    void lcd_drawLfo_RateData(uint8_t lfoNum_);
    void lcd_drawLfo_PhaseData(uint8_t lfoNum_);
    void lcd_drawLfo_InvertData(uint8_t lfoNum_);
    void lcd_drawLfo_DepthData(uint8_t lfoNum_);
    // Layer inst menu functions
    void lcd_drawLayerInst0Menu(uint8_t layerNum_, bool graph_);
    void lcd_drawLayerInst1Menu(uint8_t layerNum_);
    void lcd_drawLayerInst2Menu(uint8_t layerNum_);
    void lcd_drawLayerInst_InstData(uint8_t layerNum_);
    void lcd_drawLayerInst_SampleData(uint8_t layerNum_);
    void lcd_drawLayerInst_GraphData(uint8_t layerNum_);
    void lcd_drawLayerInst_LevelData(uint8_t layerNum_);
    void lcd_drawLayerInst_PitchData(uint8_t layerNum_);
    void lcd_drawLayerInst_DirectionData(uint8_t layerNum_);
    void lcd_drawLayerInst_ResolutionData(uint8_t layerNum_);
    void lcd_drawLayerInst_StartData(uint8_t layerNum_);
    void lcd_drawLayerInst_EndData(uint8_t layerNum_);
    void lcd_drawLayerInst_TimingData(uint8_t layerNum_);
    void lcd_drawLayerInst_ProbabilityData(uint8_t layerNum_);
    void lcd_drawLayerInst_EqData(uint8_t layerNum_);
    void lcd_drawLayerInst_FilterData(uint8_t layerNum_);
    void lcd_drawLayerInst_EffectData(uint8_t layerNum_);
    void lcd_drawLayerInst_ReverbData(uint8_t layerNum_);
    // Layer song menu functions
    void lcd_drawLayerSongMenu(uint8_t layerNum_);
    void lcd_drawLayerSong_BeatFillTypeData(uint8_t layerNum_);
    void lcd_drawLayerSong_BeatFillPatternData(uint8_t layerNum_);
    void lcd_drawLayerSong_BeatFillTimeData(uint8_t layerNum_);
    void lcd_drawLayerSong_BeatFillLevelData(uint8_t layerNum_);
    void lcd_drawLayerSong_BeatFillGraphData(uint8_t layerNum_);
    void lcd_drawLayerSong_MoveData(uint8_t layerNum_);
    void lcd_drawLayerSong_ShiftData(uint8_t layerNum_);
    // Layer tab functions
    void lcd_drawLayerTab(uint8_t layerNum_);
    void lcd_drawLayerBox(uint8_t layerNum_);
    void lcd_drawLayerTab_NumData(uint8_t layerNum_);
    void lcd_drawLayerTab_InstData(uint8_t layerNum_);
    void lcd_drawLayerTab_Mute(uint8_t layerNum_);
    void lcd_drawLayerTab_Fill(uint8_t layerNum_);
    void lcd_drawLayerTab_Style(uint8_t layerNum_);
    // Transition functions
    void lcd_drawTransition();
    void checkMenuTransition(Menu menu_, bool mode_);
    void checkEncoderTransition(EncoderFunc function_, bool mode_);
    // Play functions
    void lcd_drawPlay();
    void lcd_drawIcon();
    void lcd_drawCopyPaste();
    void lcd_drawCountDown();
    void lcd_clearCountDown();
    void lcd_restartPlay();
    void lcd_resetPlay();
    void lcd_redrawPlay();
    void lcd_cleanEndPlay();
    void lcd_invertPlayColor();
    void lcd_resetPlayColor();
    // Song functions
    void lcd_calculateSongX();
    void lcd_drawMeasureBar();
    void lcd_drawBeat(uint8_t layerNum_, uint8_t bankNum_, uint8_t beatNum_, bool selected_);
    void lcd_clearBeat(uint8_t layerNum_, uint8_t bankNum_, uint8_t beatNum_);
    void lcd_drawSong(uint8_t layerNum_, uint8_t bankNum);
    void lcd_clearSong(uint8_t layerNum_, uint8_t bankNum);
    void lcd_clearInterval(uint8_t layerNum_, uint8_t bankNum, uint16_t startInterval_, uint16_t endInterval_);

    /* Menu Functions -------------------------------------------- */

    void preMenuLayerClear();

    /* Global Functions ------------------------------------------ */

    void global_select();

    /* File Functions -------------------------------------------- */

    void file_select();

    void file_menuRight();
    void file_menuLeft();
    void file_menuUp();
    void file_menuDown();

    void file_newSelect();
    void file_newAction();
    void file_loadSelect();
    void file_loadAction();
    void file_saveSelect();
    void file_saveAction();
    void file_clearSelect();
    void file_clearAction();

    /* Drumkit Functions ----------------------------------------- */

    void drumkit_select();

    void drumkit_menuRight();
    void drumkit_menuLeft();
    void drumkit_menuUp();
    void drumkit_menuDown();

    void drumkit_newSelect();
    void drumkit_newAction();
    void drumkit_loadSelect();
    void drumkit_loadAction();
    void drumkit_saveSelect();
    void drumkit_saveAction();
    void drumkit_clearSelect();
    void drumkit_clearAction();

    /* Rhythm Functions ------------------------------------------ */

    void rhythm_select();
    void rhythm_reset();

    void rhythm_menuRight();
    void rhythm_menuLeft();
    void rhythm_menuUp();
    void rhythm_menuDown();

    void rhythm_setTempo(uint8_t tempo_);
    void rhythm_setMeasure(uint8_t measure_);
    void rhythm_setBar(uint8_t bar_);
    void rhythm_setLoop(uint8_t bars_);
    void lcd_loopPlay();
    uint8_t loopBars = 0;                                // v2.11 LOOP (ADD + BAR): bars looped, 0 = off
    volatile uint16_t loopStartInterval = 0;             // the looped block, read by the sequencer interrupt
    volatile uint16_t loopEndInterval = 0;               // 0 = no loop
    void rhythm_setQuantize(uint8_t quantize_);
    void rhythm_setSwing(uint8_t swing_);
    void rhythm_setSwingGrid(uint8_t grid_);
    void rhythm_applySwing();
    uint16_t swingPlayInterval(uint16_t stored_) const { return swing::apply(stored_, swingGridTicks, swingOffsetTicks, barInterval); }
    uint16_t swingStoreInterval(uint16_t played_) const { return swing::unapply(played_, swingGridTicks, swingOffsetTicks, barInterval); }

    /* Mixer Functions ------------------------------------------- */

    void mixer_select();
    void mixer_reset();

    void mixer_menuRight();
    void mixer_menuLeft();
    void mixer_menuUp();
    void mixer_menuDown();

    void mixer_setMasterVolume(uint8_t volume_);
    void mixer_setHpVolume(uint8_t volume_);
    void mixer_setLoVolume(uint8_t volume_);
    void mixer_setLiVolume(uint8_t volume_);
    void mixer_setLiIn(uint8_t mode_);
    void mixer_setPan(uint8_t pan_);
    void mixer_setLimiter(uint8_t limiter_);
    void mixer_setNormalize(bool active_);

    void mixer_setMasterMute(bool mute_);
    void mixer_setHpMute(bool mute_);
    void mixer_setLoMute(bool mute_);
    void mixer_setLiMute(bool mute_);

    void mixer_masterVolumeTransition(float volumeFloat_);
    void mixer_panTransition(float volumeLeftFloat_, float volumeRightFloat_);
    void mixer_calculateMasterVolumeTransition();
    void mixer_calculatePanTransition();

    /* Metronome Functions --------------------------------------- */

    void metro_select();
    void metro_reset();

    void metro_menuRight();
    void metro_menuLeft();
    void metro_menuUp();
    void metro_menuDown();

    void metro_setActive(bool active_);
    void metro_setPrecount(bool precount_);
    void metro_setSample(uint8_t sample_);
    void metro_setVolume(uint8_t volume_);

    void metro_volumeTransition(float volumeFloat);
    void metro_calculateVolumeTransition();

    /* Io Functions ---------------------------------------------- */

    void io_select();
    void io_reset();

    void io_menuRight();
    void io_menuLeft();
    void io_menuUp();
    void io_menuDown();

    void io_setSyncIn(uint8_t mode_);
    void io_setSyncOut(uint8_t mode_);
    void io_setSyncInPpqn(uint8_t ppqnIdx_);
    void io_setSyncOutPpqn(uint8_t ppqnIdx_);
    void io_setMidiIn(uint8_t mode_);
    void io_setMidiOut(uint8_t mode_);
    void io_setMidiInChannel(uint8_t channel_);
    void io_setMidiOutChannel(uint8_t channel_);

    /* Eq Functions ---------------------------------------------- */

    void eq_select();
    void eq_reset();

    void eq_menuRight();
    void eq_menuLeft();
    void eq_menuUp();
    void eq_menuDown();

    void eq_setActive(bool active_);
    void eq_setQ(uint8_t q_);
    void eq_setFreqLowShelf(uint8_t freq_);
    void eq_setGainLowShelf(uint8_t gain_);
    void eq_setFreqHighShelf(uint8_t freq_);
    void eq_setGainHighShelf(uint8_t gain_);
    void eq_setFreqPeak(uint8_t peakNum_, uint8_t freq_);
    void eq_setGainPeak(uint8_t peakNum_, uint8_t gain_);

    void eq_genTransition(EqTransitionMode mode_, bool activeActive_, bool targetActive_);
    void eq_calculateActiveTransition();

    /* Filter Functions ------------------------------------------ */

    void filter_select(uint8_t filterNum_);
    void filter_reset(uint8_t filterNum_);

    void filter_menuRight();
    void filter_menuLeft();
    void filter_menuUp();
    void filter_menuDown();

    void filter_setActive(uint8_t filterNum_, bool active_);
    void filter_setType(uint8_t filterNum_, uint8_t type_);
    void filter_setSlope(uint8_t filterNum_, uint8_t slope_);
    void filter_setFrequency(uint8_t filterNum_, uint8_t freq_);
    void filter_setResonance(uint8_t filterNum_, uint8_t res_);
    void filter_setDrive(uint8_t filterNum_, uint8_t drive_);
    void filter_setDry(uint8_t filterNum_, uint8_t dry_);
    void filter_setWet(uint8_t filterNum_, uint8_t wet_);

    void filter_genTransition(uint8_t filterNum_, FilterTransitionMode mode_, bool activeActive_, bool targetActive_, uint8_t activeType_, uint8_t targetType_);
    void filter_mixTransition(uint8_t filterNum_, float dryFloat, float wetFloat);
    void filter_calculateGenTransition(uint8_t filterNum_);
    void filter_calculateMixTransition(uint8_t filterNum_);

    /* Effect Functions ------------------------------------------ */

    void effect_select(uint8_t effectNum_);
    void effect_reset(uint8_t effectNum_);

    void effect_menuRight();
    void effect_menuLeft();
    void effect_menuUp();
    void effect_menuDown();

    void effect_setActive(uint8_t effectNum_, bool active_);
    void effect_setType(uint8_t effectNum_, uint8_t type_);
    void effect_setAData(uint8_t effectNum_, uint8_t subEffectNum_, uint8_t aData_);
    void effect_setBData(uint8_t effectNum_, uint8_t subEffectNum_, uint8_t bData_);
    void effect_setCData(uint8_t effectNum_, uint8_t subEffectNum_, uint8_t cData_);
    void effect_setDData(uint8_t effectNum_, uint8_t subEffectNum_, uint8_t dData_);
    void effect_setEData(uint8_t effectNum_, uint8_t subEffectNum_, uint8_t eData_);
    void effect_setFData(uint8_t effectNum_, uint8_t subEffectNum_, uint8_t fData_);

    void effect_genTransition(uint8_t effectNum_, EffectTransitionMode mode_, bool activeActive_, bool targetActive_, uint8_t activeType_, uint8_t targetType_);
    void effect_mixTransition(uint8_t effectNum_, float dryFloat_, float wetFloat_);
    void effect_calculateGenTransition(uint8_t effectNum_);
    void effect_calculateMixTransition(uint8_t effectNum_);
    void effect_updateMixFloats(uint8_t effectNum_);

    void effect_cleanMemory(uint8_t effectNum_, uint8_t type_);

    /* Reverb Functions ------------------------------------------ */

    void reverb_select();
    void reverb_reset();

    void reverb_menuRight();
    void reverb_menuLeft();
    void reverb_menuUp();
    void reverb_menuDown();

    void reverb_setActive(bool active_);
    void reverb_setSize(uint8_t size_);
    void reverb_setDecay(uint8_t decay_);
    void reverb_setDamping(uint8_t damping_);
    void reverb_setPreDelay(uint8_t preDelay_);
    void reverb_setSurround(uint8_t surround_);
    void reverb_setDry(uint8_t dry_);
    void reverb_setWet(uint8_t wet_);

    void reverb_genTransition(ReverbTransitionMode mode_, bool activeActive_, bool targetActive_);
    void reverb_mixTransition(float dryFloat, float wetFloat);
    void reverb_calculateGenTransition();
    void reverb_calculateMixTransition();

    /* Lfo Functions --------------------------------------------- */

    void lfo_select(uint8_t lfoNum_);
    void lfo_reset(uint8_t lfoNum_);

    void lfo_menuRight();
    void lfo_menuLeft();
    void lfo_menuUp();
    void lfo_menuDown();

    void lfo_setActive(uint8_t lfoNum_, uint8_t active_);
    void lfo_setType(uint8_t lfoNum_, uint8_t type_);
    void lfo_setRate(uint8_t lfoNum_, uint8_t rate_);
    void lfo_setPhase(uint8_t lfoNum_, uint8_t phase_);
    void lfo_setInvert(uint8_t lfoNum_, bool invert_);
    void lfo_setDepth(uint8_t lfoNum_, uint8_t depth_);

    void lfo_copy();
    void lfo_paste();

    /* Layer Functions ------------------------------------------- */

    // note_: scale degree (TONE/SYNTH layers); lengthIntervals_: time until the next beat, for the
    // SYNTH gate (0 = an eighth note, for pads and auditions)
    // beatFlags_: kPlaySlideIn / kPlayTieOut (SLIDE)
    void layer_playBeat(uint8_t layerNum_, float fillVolMultiplier_, int8_t note_ = 0, uint16_t lengthIntervals_ = 0, uint8_t beatFlags_ = 0);
    void layer_playVoice(uint8_t layerNum_, float fillVolMultiplier_, int8_t note_, uint16_t lengthIntervals_, uint8_t beatFlags_);  // one layer only
    uint8_t layer_keyLayer(uint8_t layerNum_) const;  // v2.04: whose ROOT/SCALE this layer plays in
    // v2.04: a harmony layer plays the followed layer's notes, not its own beats.
    bool layer_follows(uint8_t layerNum_) const { return (layerLibrary[layerNum_].followLayer >= 0) && tone::playsNotes(layerLibrary[layerNum_].toneMode); }

    /* Layer Inst Functions -------------------------------------- */

    void layerInst_select(uint8_t layerNum_);
    void layerInst_reset(uint8_t layerNum_);

    void layerInst_menuRight();
    void layerInst_menuLeft();
    void layerInst_menuUp();
    void layerInst_menuDown();

    void layerInst_setInstSelected(uint8_t layerNum_, int16_t inst_);
    void layerInst_setInstLoaded(uint8_t layerNum_);
    void layerInst_setSampleSelected(uint8_t layerNum_, int16_t sample_);
    void layerInst_setSampleLoaded(uint8_t layerNum_);
    void layerInst_clearSampleSector(uint8_t sectorNum_);

    void layerInst_setLevel(uint8_t layerNum_, uint8_t level_);
    void layerInst_setPitch(uint8_t layerNum_, uint8_t pitch_);
    void layerInst_setDirection(uint8_t layerNum_, uint8_t direction_);
    void layerInst_setResolution(uint8_t layerNum_, uint8_t resolution_);
    void layerInst_setStart(uint8_t layerNum_, uint8_t start_);
    void layerInst_setEnd(uint8_t layerNum_, uint8_t end_);
    void layerInst_setTiming(uint8_t layerNum_, uint8_t timing_);
    void layerInst_setProbability(uint8_t layerNum_, uint8_t probability_);

    void layerInst_setLfoLevel(uint8_t layerNum_, uint8_t lfo_);
    void layerInst_setLfoPitch(uint8_t layerNum_, uint8_t lfo_);
    void layerInst_setLfoDirection(uint8_t layerNum_, uint8_t lfo_);
    void layerInst_setLfoResolution(uint8_t layerNum_, uint8_t lfo_);
    void layerInst_setLfoStart(uint8_t layerNum_, uint8_t lfo_);
    void layerInst_setLfoEnd(uint8_t layerNum_, uint8_t lfo_);
    void layerInst_setLfoTiming(uint8_t layerNum_, uint8_t lfo_);
    void layerInst_setLfoProbability(uint8_t layerNum_, uint8_t lfo_);

    void layerInst_setEq(uint8_t layerNum_, uint8_t eq_);
    void layerInst_setFilter(uint8_t layerNum_, uint8_t filter_);
    void layerInst_setEffect(uint8_t layerNum_, uint8_t effect_);
    void layerInst_setReverb(uint8_t layerNum_, uint8_t reverb_);

    void layerInst_calculateMixMode(uint8_t layerNum_);

    void layerInst_setMute(uint8_t layerNum_, bool mute_);
    void layerInst_setFill(uint8_t layerNum_, bool fill_);
    void layerInst_setStyle(uint8_t layerNum_, bool style_);

    void layerInst_copy();
    void layerInst_paste();

    /* Layer Song Functions -------------------------------------- */

    void layerSong_select(uint8_t layerNum_, uint8_t bankNum_);
    void layerSong_reset(uint8_t layerNum_, uint8_t bankNum_);

    void layerSong_menuRight();
    void layerSong_menuLeft();
    void layerSong_menuUp(uint8_t tab_);
    void layerSong_menuDown(uint8_t tab_);

    void layerSong_beatRight();
    void layerSong_beatLeft();

    // hasNote_: give the beat note_ (TONE keyboard recording); a beat already at that position
    // then takes the new note. Without it the note of an existing beat is left alone.
    void layerSong_setBeat(uint8_t layerNum_, uint8_t bankNum_, uint16_t interval_, uint8_t fillType_, uint8_t fillPattern_, uint8_t fillTime_, uint8_t fillLevel_, bool selected_, bool hasNote_ = false, int8_t note_ = 0);
    void layerSong_setSelectedBeatFill(uint8_t fillType_, uint8_t fillPattern_, uint8_t fillTime_, uint8_t fillLevel_);
    void layerSong_setSelectedBeatFillTime(uint8_t fillTime_);
    void layerSong_setSelectedBeatFillLevel(uint8_t fillLevel_);
    void layerSong_generateBeat(uint8_t type);
    void layerSong_shiftSelectedBeat(bool direction_);

    /* Layer Song EUCLID Page ------------------------------- */

    bool euclidPageActive() const { return (menu == LAYER_SONG_MENU) && (layerSongPage == 1); }
    void layerSong_togglePage();
    void euclid_captureBase();
    void euclid_computePattern();
    void euclid_apply();
    void euclid_restore();
    void euclid_change(EncoderFunc function_, bool up_);
    void lcd_drawLayerSongEuclidMenu(uint8_t layerNum_);
    void lcd_drawEuclidData(uint8_t slot_);
    void lcd_drawEuclidStrip();
    void lcd_drawEuclidCell(uint8_t step_, bool playing_);
    void lcd_updateEuclidPlayhead();

    /* Layer Song NOTE Page / TONE Layers --------------------- */

    bool notePageActive() const { return (menu == LAYER_SONG_MENU) && (layerSongPage == 2); }
    bool layerSongAltPageActive() const { return (menu == LAYER_SONG_MENU) && (layerSongPage != 0); }  // EUCLID, NOTE or ARP
    void note_captureBase();
    void note_restore();
    void note_change(EncoderFunc function_, bool up_);
    void note_audition();
    int8_t note_auditionNote(uint8_t layerNum_);
    bool noteKeysActive() const;            // NOTE page of a TONE layer: the pads are a scale keyboard
    void note_padPressed(uint8_t pad_);
    void note_shiftKeys(bool up_);
    void note_melody(bool fresh_);          // fresh: new melody (ADD hold); else variation (ADD tap)
    // v2.08: a key of the pad keyboard or of a MIDI keyboard went down (keyId_: pad 0..9, MIDI 1000 + key).
    void note_keyDown(int8_t degree_, float velocity_, bool hold_, int16_t keyId_);
    void note_midiIn(const midiin::Event& event_);  // main loop: a queued MIDI IN note
    midiin::Parser midiNoteParser;                   // UART ISR
    midiin::Queue midiNoteQueue;                     // UART ISR -> main loop

    /* Layer Song ARP Page / Arpeggiator (v2.08) ------------ */

    bool arpPageActive() const { return (menu == LAYER_SONG_MENU) && (layerSongPage == 3); }
    void arp_change(EncoderFunc function_, bool up_);
    void arp_off();                                  // CLEAR tap on the ARP page
    void lcd_drawLayerSongArpMenu(uint8_t layerNum_);
    void lcd_drawArpData(uint8_t slot_);
    void lcd_drawArpStrip();
    bool arp_wants(uint8_t layerNum_) const;        // this layer's notes become arpeggios
    void arp_start(uint8_t layerNum_, float velocity_, int8_t note_, uint16_t lengthIntervals_, uint8_t beatFlags_);
    void arp_stop(uint8_t layerNum_);               // ends a running arpeggio (its last note fades)
    void arp_releaseVoices(uint8_t layerNum_);      // the layer's sounding note, and its followers', fade
    void arp_tick();                                // sequencer timer ISR, every interval, also while stopped
    struct ArpRun {
        bool active = false;
        bool held = false;           // runs until the pad / MIDI key is let go (note_releaseHeld)
        bool fromSequencer = false;  // ends when the transport stops
        int8_t base = 0;             // the played note (scale degree)
        float velocity = 1.0f;
        uint8_t flags = 0;           // kPlayVelocity of the key that started it
        uint32_t step = 0;           // arp notes played so far
        uint16_t countdown = 0;      // intervals until the next arp note
        uint32_t remaining = 0;      // intervals the arpeggio still lasts (held: a 60 s safety cap)
        uint16_t gateLeft = 0;       // TONE layers: intervals until the sounding arp note fades
    };
    ArpRun arpRun[kLayerLibrarySize];                // written by the main loop only with interrupts off
    uint32_t arpRandom = 0x2545F491u;

    /* SYNTH Layers ----------------------------------------- */

    bool layerSounds(uint8_t layerNum_) const;   // has something to play: a loaded sample, or SYNTH mode
    bool synthLayerSelected() const;             // the selected layer is a SYNTH layer
    bool synthInstPageActive() const;            // Layer Inst menu showing a SYNTH layer's pages
    uint8_t layerInstPage() const;               // SYNTH: the shown SynthPage (row of kEncoderSynthFunction)
    EncoderFunc synthFunctionAt(uint8_t page_, uint8_t slot_) const;  // knob of a synth page (v2.10: DRUM/SHAPE for drums)
    bool selectedIsDrum() const;                 // v2.10: the selected layer's synth sound is a drum
    void synth_playBeat(uint8_t layerNum_, float fillVolMultiplier_, int8_t note_, uint16_t lengthIntervals_, uint8_t beatFlags_);
    void note_setSlide(bool slide_);             // NOTE page: ADD + UP / DOWN on the selected beat
    void synth_change(EncoderFunc function_, bool up_);
    float synth_lfoIncrement(uint8_t layerNum_) const;  // layer LFO phase step per sample (audio ISR)
    uint8_t synthPage = SYNTH_PAGE_SOUND;                // which SynthPage is shown (with the matching LAYER_INST_x_MENU)
    uint8_t synthPageNow() const;                        // synthPage, made consistent with `menu`
    bool synthPageIs(uint8_t page_) const { return synthInstPageActive() && (synthPageNow() == page_); }
    bool synthLfoPageActive() const { return synthPageIs(SYNTH_PAGE_LFO); }
    uint8_t synthSlotOf(EncoderFunc function_) const;    // knob slot of a function on the shown synth page
    // SOUND page: presets. Factory 0..kFactoryPresetCount-1, then USER 01..16.
    int16_t synthPresetIndex[kLayerLibrarySize] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1};  // last loaded (-1 = own sound)
    uint8_t synthSaveSlot = 0;                           // SAVE TO: USER 01..16
    synth::Params synthUserPresets[synth::kUserPresetCount];
    bool synthUserUsed[synth::kUserPresetCount] = {};
    char synthStatus[24] = "";                           // one-line message on the SOUND page ("SAVED TO USER 03")
    // Undo (CLEAR tap on a synth page): the sound from when the Layer Instrument menu was opened.
    synth::Params synthUndoParams;
    int8_t synthUndoLayer = -1;
    // ADD on the OSC/FILTER/AMP/LFO pages: tap = variation, hold = random sound (on release).
    bool synthAddPending = false;
    bool synthRandomKeyFlag = false;                     // long-key timer running for it
    volatile bool synthRandomLongFlag = false;           // long-key ISR: held long enough
    // PAD HOLD: the pad whose note is held (monophonic: the newest press wins) and the release
    // requests for the audio ISR (it shortens the synth gate / fades the sample out).
    int8_t padHoldLayer = -1;
    int16_t padHoldKey = -1;  // pad 0..9, or (v2.08) 1000 + MIDI key
    volatile bool synthReleasePending[kLayerLibrarySize] = {};
    volatile bool toneReleasePending[kLayerLibrarySize] = {};
    // Recording with PAD HOLD: the beat that was just written while its pad is still down. The
    // sequencer skips it (the pad note is already sounding) and the release stores its length.
    volatile int8_t holdRecLayer = -1;
    volatile uint8_t holdRecBank = 0;
    volatile uint16_t holdRecStart = 0;                  // quantized start of the beat
    uint16_t holdRecPress = 0;                           // playInterval when the pad went down
    // TONE layers playing a recorded held note: sequencer ticks left until it fades out.
    volatile uint16_t toneHoldLeft[kLayerLibrarySize] = {};
    void note_padReleased(uint8_t pad_);
    void note_releaseHeld();
    void note_finishHoldRec();
    int16_t synth_matchPreset(uint8_t layerNum_) const;
    void synth_soundName(uint8_t layerNum_, char* name_, size_t size_) const;
    uint16_t layerSong_quantizeStart(uint16_t interval_) const;

    // VISUALS mode (v1.14): full-screen music visuals. HOME (CENTER) on the home screen turns it
    // on; LEFT/RIGHT = style, UP/DOWN = colours, HOME = off; a menu key leaves and opens its menu.
    // Pads, transport and the home-screen knobs keep working underneath.
    volatile bool visualActive = false;
    uint8_t visualScene = 0;
    uint8_t visualTheme = 0;
    bool visualSceneReady = false;
    uint32_t visualTick = 0;
    uint32_t visualFrame = 0;
    uint32_t visualHintUntil = 0;
    bool visualHintShown = false;
    void visual_enter();
    void visual_exit();
    void visual_service();
    void visual_filterKeys();
    void visual_restoreScreen();
    void visual_analyze();
    void visual_initScene();
    void visual_drawScene();
    void visual_drawHint(bool show_);
    void visual_runScene(bool init_);
    void visual_drawOverlay();
    bool visualAuto = false;       // v2.06: ADD = a new style every 16 bars
    bool visualOverlay = false;    // v2.06: CLEAR = tempo / bar / project in a corner
    uint32_t visualAutoBars = 0;
    uint32_t visualAutoMs = 0;
    uint32_t visualLastBar = 0;
    void visual_sceneClassic(bool init_);
    void visual_sceneShowtime(bool init_);
    void visual_sceneSuperscope(bool init_);
    void visual_sceneMouth(bool init_);
    void visual_sceneEyeballs(bool init_);
    void visual_sceneSpeaker(bool init_);
    void visual_sceneDemo(bool init_);
    void visual_sceneSunset(bool init_);
    void visual_sceneStepGrid(bool init_);
    void visual_sceneOrbit(bool init_);
    void visual_sceneSpectro(bool init_);
    void visual_sceneGeiss(bool init_);
    void visual_sceneMilk(bool init_);
    void visual_sceneRobot(bool init_);
    void visual_sceneCrowd(bool init_);
    void visual_scenePiano(bool init_);
    void visual_sceneKeyWheel(bool init_);
    void visual_sceneMandala(bool init_);
    void visual_sceneRidges(bool init_);
    void visual_sceneLife(bool init_);
    void synth_captureUndo();
    void synth_undo();
    void synth_loadPreset(int16_t index_);
    void synth_saveUser();
    void synth_randomize(bool fresh_);
    void synth_addPressed();
    void synth_addReleased();
    void synth_soundChanged();                           // redraw the page + audition after a whole-sound change
    void sd_loadSynthUser();
    SdResult sd_saveSynthUser();
    void lcd_drawSynthSoundGraph();
    void lcd_drawSynthAmpGraph();
    void lcd_drawSynthLfoGraph();
    void lcd_drawSynthModGraph();                        // v2.05 MOD page
    void lcd_drawDrumGraph(uint8_t page_);               // v2.10 DRUM / SHAPE pages: the hit, drawn from the real engine

    // v2.11 center panel (ControllerPanel.cpp): live graphs over the beat grid in the sound menus
    uint8_t panelKind = 0;                               // panel::Kind on screen (0 = the beat grid is shown)
    uint32_t panelTick = 0;
    bool panelEnabled = true;
    uint8_t panelGlobalView = 0;                         // GLOBAL: 0 the songs, 1 the DSP view, 2 ABOUT (held ADD + HOME steps on)
    uint32_t panelAboutKey = 0;                          // ABOUT: what its changing values were drawn from
    uint8_t panel_kindForMenu() const;
    bool panel_buildView(panel::View& v);
    void panel_buildFlow(panel::FlowView& v);
    void panel_toggleFlow();
    void panel_aboutValues(char (*v)[20]);
    void panel_drawAbout(bool full);
    void panel_open();
    void panel_close();
    void panel_forget();
    void panel_service();
    const float* lfo_table(uint8_t type_, uint16_t& length_) const;  // ControllerLayer.cpp
    void lcd_updateSynthLfoCursor();                     // main loop: the moving position on the LFO page
    int16_t synthLfoCursorX = -1;
    uint32_t synthLfoCursorTick = 0;
    void synth_silence(uint8_t layerNum_);       // stops the voice (mode change, reset)
    void lcd_drawSynthPage(uint8_t layerNum_);
    void lcd_drawSynthData(uint8_t slot_);
    void lcd_drawSynthGraph();
    void tone_setGlide(uint8_t layerNum_, uint8_t glide_);
    void tone_resetLayer(uint8_t layerNum_);
    void tone_resetAll();
    void tone_setMode(uint8_t layerNum_, uint8_t mode_);  // DRUM / TONE / SYNTH, click-free
    void sd_loadDrumkitSynth(const char* drumkitName_);   // optional synth tail of a drumkit
    void lcd_drawLayerSongNoteMenu(uint8_t layerNum_);
    void lcd_drawNoteData(uint8_t slot_);
    void lcd_drawNoteStrip();
    void lcd_redrawNotePage();
    void noteFileName(uint8_t fileNum_, char* name_, size_t size_);
    void projectFileName(uint8_t fileNum_, char* name_, size_t size_);  // .rwf; kAutosaveFileNum = the auto-save
    SdResult sd_saveNotes(const char* path_, bool& written_);
    void sd_loadNotes(uint8_t fileNum_);

    /* AUTOSAVE + crash-safe saving (v2.01, ControllerAutosave.cpp) ------- */

    bool autosaveEnabled = true;       // File menu knob 5, kept in System.rwp
    bool autosavePending = false;      // an auto-save waits to be resumed (System.rwp)
    bool autosaveDirty = false;        // changed since the last auto-save
    bool autosaveSavedOnce = false;
    uint32_t autosaveLastInput = 0;
    uint32_t autosaveLastSave = 0;
    int8_t currentFileSlot = -1;       // project slot the session came from / was saved to
    void autosave_noteInput();
    void autosave_service();           // main loop
    void autosave_setEnabled(bool on_);
    void autosave_askResume();         // end of boot

    /* Crash notice (v2.09, crash_log.h) ------------------------- */
    CrashInfo bootCrash = {};
    bool bootCrashFound = false;
    void crash_showNotice();  // end of boot: "RESTARTED AFTER A CRASH" + where
    void autosave_answerResume(bool yes_);
    void autosave_writePending(bool pending_);
    void lcd_drawFile_AutosaveData();
    void sd_beginSafeSave();           // finishes / discards an earlier save, clears the temp files
    SdResult sd_commitSafeSave(const char* main_, const char* side_, uint8_t sideMode_);
    bool sd_applyCommit();
    void sd_recoverSave();             // power-on

    /* Names for projects and drumkits (v2.02, ControllerName.cpp) ----------- */

    char projectName[pname::kLength + 1] = "          ";  // the session's project, saved with it
    char kitName[pname::kLength + 1] = "          ";      // the session's drumkit, saved with it
    char fileSlotName[pname::kLength + 1] = "          "; // File menu: name of the slot under the cursor
    char kitSlotName[pname::kLength + 1] = "          ";  // Drumkit menu: same
    uint8_t nameCursor = 0;                              // 0..9, the NAME knob edits this character
    uint32_t nameSeed = 0;
    char* name_target();                                 // projectName in the File menu, kitName in the Drumkit menu
    void name_initialize();                              // boot: fresh random names
    void name_changeChar(bool up_);
    void name_moveCursor(bool right_);
    void name_random();
    void name_roll(char* name_);                         // new random name, different from the current one
    void lcd_drawName_Row();                            // knobs 6-8 of the File / Drumkit menu
    void lcd_drawName_Data();
    void lcd_drawSlotLabel(uint8_t tab_, bool drumkit_); // LOAD/SAVE/CLEAR value: slot name or FILE_007

    /* Audio CPU Meter -------------------------------------- */

    void cpu_service();  // main loop: refreshes the IO menu readout a few times per second
    void cpu_resetPeak();
    void lcd_drawIo_CpuData();
    void lcd_drawIo_CpuPeakData();

    /* Song Mode --------------------------------------------- */

    void song_change(EncoderFunc function_, bool up_);
    void song_setMode(uint8_t mode_);
    void song_startIfAtTop();        // play(): start the chain when playing from the top
    void song_rewind();              // reset(): back to step 1
    void song_onLoopEnd(bool& stop_);  // interruptPlay(), at every loop end
    void song_onFileLoaded();
    void song_service();             // main loop: redraw after ISR updates
    void lcd_drawRhythm_SongData();
    void lcd_drawRhythm_SongStepData();
    void lcd_drawRhythm_SongPartData();
    void lcd_drawRhythm_SongRepeatData();

    /* Sample Preview --------------------------------------- */

    void preview_request(uint8_t layerNum_);   // debounced: starts after the knob rests
    bool preview_start(uint8_t layerNum_);     // immediate
    void preview_stop();                       // fade out, cancel streaming, free the SD buffer
    void preview_service();                    // main loop: debounce + stream one chunk
    bool preview_streamChunk();
    void preview_finishStreaming();
    void preview_showIndicator(bool show_);
    void metro_setPreviewActive(bool active_);
    void metro_setPreviewLevel(uint8_t level_);
    void lcd_drawMetro_PreviewData();
    void lcd_drawMetro_PreviewLevelData();
    void lcd_drawMetro_SwingData();
    void lcd_drawPluckGraph(uint8_t page_);
    void lcd_drawMetro_SwingGridData();
    void layerSong_moveSelectedBeat(bool direction_);
    void layerSong_shiftAllBeats(bool direction_);
    void layerSong_insertBeat();
    void layerSong_redrawEdited();
    int8_t layerSong_rebuildBank(uint8_t layerNum_, uint8_t bankTab_, BeatSnapshot* beats_, uint8_t count_, int8_t track_);
    uint8_t layerSong_snapshotBank(uint8_t layerNum_, uint8_t bankTab_, BeatSnapshot* beats_);
    void layerSong_resetSelectedBeat();
    void layerSong_resetBeats(uint8_t layerNum_, uint8_t bankNum_, uint16_t startInterval_);
    void layerSong_resetAllBeats(uint8_t layerNum_, uint8_t bankNum_);
    void layerSong_quantizeActiveBeats(uint8_t layerNum_, uint8_t bankNum_);
    void layerSong_arrangeActiveBeats(uint8_t layerNum_, uint8_t bankNum_, bool duplicate_, bool collect_, bool sort_, bool lastFill_);
    void layerSong_calculateLastActiveBeatNum(uint8_t layerNum_, uint8_t bankNum_);
    void layerSong_calculatePlayBeatNum(uint8_t layerNum_, uint8_t bankNum_, uint16_t playInterval_);
    void layerSong_calculateBeatFill(uint8_t layerNum_, uint8_t bankNum_, uint8_t beatNum_, uint8_t fillType_, uint8_t fillPattern, uint8_t fillTime_, uint8_t fillLevel_);
    void layerSong_calculateBeatFillTime(uint8_t layerNum_, uint8_t bankTab_, uint8_t beatNum_, uint8_t fillTime_);
    void layerSong_calculateBeatFillLevel(uint8_t layerNum_, uint8_t bankTab_, uint8_t beatNum_, uint8_t fillLevel_);

    void layerSong_copy();
    void layerSong_paste();

    void layerSong_selectBank(uint8_t bankNum_);
    void layerSong_triggerBank(uint8_t bankNum_);

    /* Play Functions -------------------------------------------- */

    void record();
    void play();
    void stop();
    void reset();

    void triggerStop();
    void triggerReset();

    /* Audio Functions ------------------------------------------- */

    void processAudioBlock(uint32_t* inputBuffer_, uint32_t* outputBuffer_);

    void processAudioReceive(uint32_t* inputtBuffer);
    void processAudioMetronome();
    void processAudioLayer();
    void processAudioEq();
    void processAudioFilter();
    void processAudioEffect();
    void processAudioReverb();
    void processAudioSend(uint32_t* outputBuffer);

    float processAudioFilterHelper(uint8_t filterNum_, float audio_);
    float processAudioEffectHelper(uint8_t effectNum_, float audio_);
    float processAudioLpfHelper(uint8_t lpfNum_, float audio_);

    /* Interrupt Functions --------------------------------------- */

    void interruptPlay();

    void interruptMidiTxClock();
    void startMidiTx();

    void interruptSyncInPulse();
    void interruptSyncInGate();

    void interruptTransition();

    void interruptSystemPreset();
    void interruptEncoderPreset();

    void interruptEncoderRead(uint8_t encoder_);

    void interruptFuncButtonRead();

    void interruptLayerKeypadRead();
    void interruptLeftKeypadRead();
    void interruptRightKeypadRead();

    void interruptUpKeyRead();
    void interruptDownKeyRead();
    void interruptLongKeyRead();

    void interruptText();
    void interruptLedEq();
    void interruptSd();
    void interruptBeatSync();
    void interruptLimitAlert();

    /* Debug Functions ------------------------------------------- */

    inline void check(int32_t num_, bool side_, uint8_t line_) {
        uint16_t xPos;
        uint16_t yPos = 30 + (line_ * 10);

        switch (side_) {
            case 0:
                lcd.setAlignment(LEFT);
                xPos = 30;
                break;

            case 1:
                lcd.setAlignment(RIGHT);
                xPos = 930;
                break;
        }

        lcd.setFont(FONT_05x07);
        lcd.setForeColor(WHITE);
        lcd.setBackColor(BLACK);

        lcd.drawNumber(num_, 8, xPos, yPos);
    }
};

// clang-format on

#endif
