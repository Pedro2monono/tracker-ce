
#ifndef INTERFACE_PATTERNEDITOR_H_
#define INTERFACE_PATTERNEDITOR_H_

#include "core/modulesBase.h"

#include "mtKeyboardManager.h"
#include "mtSequencer.h"

uint8_t isMultiSelection();
uint8_t isMultiSelectionOnOneLine();
int16_t getActualStep();
int16_t getActualTrack();

uint8_t isEditMode();
void sendSelection();
void sendCopySelection();
void sendPasteSelection();
void changeSelectedStepValue(int16_t value);

// Fixed notes of the PERC drum synth, two semitones each from C5. Toms: below C5 and from C6.
struct PercElement
{
    const char* name;
    int8_t note;
};
static constexpr PercElement kPercElements[] = {
    { "Kick", 60 },    { "Snare", 62 }, { "Closed HH", 64 }, { "Open HH", 66 },
    { "Cymbal", 68 },  { "Perc", 70 },  { "Tom", 48 },
};
static constexpr uint8_t kPercElementsCount = sizeof(kPercElements) / sizeof(kPercElements[0]);

static inline const char* percElementName(int note)
{
    return (note >= 60 && note < 72) ? kPercElements[(note - 60) / 2].name : "Tom";
}

class cPatternEditor : public ModuleBase
{

  public:
    virtual void update();
    virtual void start(uint32_t options);
    virtual void stop();

    virtual void initDisplayControls();
    virtual void destroyDisplayControls() {}

    virtual void hideControlsUnderMiniMenu();

    void refreshLastUsedInstrument();

    cPatternEditor();
    virtual ~cPatternEditor() {}

    //----------------------------------

    void showDefaultScreen();
    void setDefaultScreenFunct();
    void setSwitchModuleFunct();

    void setNotePopupFunct();
    void setInstrPopupFunct();
    void setVolPopupFunct();
    void setFxListPopupFunct();

    void setKeyboardExportFunctions();
    void setOverwriteRenderFunct();

    void setKeyboardNamePatternFunctions(void (*confirmFunct)(void), bool autoNameEnabled);

    void focusOnActual();
    void moveCursorByStep();
    void moveCursorByStep(uint8_t);
    void moveCursorByStepParallel();

    void refreshPatternFromOutsideModule();
    void refreshPattern();
    void onMaxTracksChanged(uint8_t maxTracks);
    void readPatternState();
    void setPlayheadRangeFromSelection();

    void refreshEditStateFromOutsideModule();
    void refreshEditState();

    void focusOnPattern();
    void unfocusPattern();

    void changeActualTempo(int16_t value);
    void changeActualPattern(int16_t value);
    void setActualPattern(int16_t value);
    void changeActualPatternLength(int16_t value);
    void changeActualPatternLengthByDefinedValues(int16_t value);
    void setActualPatternLength(int16_t value);
    void changeActualPatternEditStep(int16_t value);
    void changeActualPatternEditStepByDefinedValues(int16_t value);
    void setActualPatternEditStep(int16_t value);

    void changeFillData(int16_t value, bool rollListOver = false);
    void changeRandomiseData(int16_t value);
    void setFillData(uint16_t value);
    void setRandomiseData(uint16_t value);

    void changneFillDataByPad(uint8_t pad);
    void changneRandomiseDataByPad(uint8_t pad);

    void setStepButtonState(uint8_t button, uint8_t state);
    void showNotePopup();
    void showInstrumentPopup();
    void showFx1Popup();
    void showFx2Popup();

    void loadPatternsStatus();
    void lightUpPadBoard();
    void clearPadBoard();

    void showMuteButtons(uint8_t state, bool midiTracks);
    void showRecordArmingButtons(uint8_t state, bool midiTracks);
    void setMuteFunct(uint8_t state);
    void setRecArmingFunct(uint8_t state);
    void setProjectSaveFlags();

    void previousTrack();
    void nextTrack();
    void previousStep();
    void nextStep();
    void changeActualStep(uint8_t direction);
    //----------------------------------

    void activateLabelsBorder();
    void activateFillPopupBorder();
    void activateRandomisePopupBorder();
    void changeFillDataByActionButton(uint8_t place);
    bool isFillPlaceValid(uint8_t place);
    void setFillPlace(uint8_t place, int8_t dir = 0);
    void changeFillPlace(int8_t diff);
    void refreshFillPlace();

    void showPattern(uint8_t forceShow = 0, uint8_t shiftPressed = 0);
    void showLength(uint8_t forceShow = 0);
    void showStep();

    void refreshPatternParams();
    void showFxInfo();

    void showEditModeLabels();
    void hideEditModeLabels();

    void fillInstrumentNames();

    void showFillNote();
    void showFillInstr();
    void showFillFx();
    void showFillMicVol();

    void showFillPopup();
    void refreshFillType();
    void refreshFillFrom();
    void refreshFillTo();
    void refreshFillParam();
    void refreshFillStep();
    void refreshFillDensity();
    void hideFillPopup();

    void activateGreenSelection();
    void activateRedSelection();
    void deactivateSelection();
    void playheadRecMode();
    void playheadNormalMode();

    void startExportSelection();
    void endExportSelection();

    void showKeyboardExport();
    void showKeyboardNameEdit(const char* title, bool autoNameEnabled);
    void hideKeyboardExport();
    void showOverwriteExportDialog();
    void hideOverwriteExportDialog();
    void showExportProgress();
    void refreshExportProgress();
    void hideExportProgress();
    void showFullMemoryInBank();
    void showFullInstrumentInBank();

    //----------------------------------
    void exportSelection();
    void setClockWarningScreenFunct();
    void showClockWarning();
    void setPreviousUsedFx(uint8_t newValue);
    uint8_t getPreviousUsedFx();
    void setPreviousUsedFxValue(uint8_t newValue);
    uint8_t getPreviousUsedFxValue();

    uint8_t saveClockConfig;
    //----------------------------------
    // Funct
    uint16_t lastPatternPosition;
    uint8_t refreshPlayheadOnScreen();

    uint16_t lastShownPatternOnTitleBar = 0;
    uint16_t lastShownPattern = 0;
    uint16_t lastShownPattern_blinkState = 0;

    uint16_t lastLength = 0;

    uint8_t isCursorInSelection();
    bool isSelectionOrCursorInMidiTracks();

    Sequencer::strPattern* seq;

    static strTrackerPattern trackerPattern;

    uint8_t editMode = 0;
    enum EditParam
    {
        EditNote = 0,
        EditInstr,
        EditFx1,
        EditFx2
    };

    enum PatternArrangement
    {
        kVerticalRevolver = 0,
        kVerticalOriginal = 1,
        kHorizontal = 2,

        kPatternArrangementCount = 3,
    };

    static constexpr uint16_t kStepNotePopupShowDelay = 500;
    static constexpr uint16_t kStepPopupShowDelay = 180;

    uint8_t editParam = 0; // 0 note, 1 instrument, 2 fx1, 3 fx 2
    uint8_t previousEditParam = 0;
    uint8_t previousFxValue = 0;
    uint8_t isSelectingNow = 0;

    uint8_t padsTempData[48];

    uint8_t currentExportState;
    uint8_t lastExportState;
    bool isLoadAfterSave;
    int8_t firstFreeInstrumentSlotFound;

    uint16_t lastPatternNumber =
      0xFFF; // do weryfikowania dezaktywacji zaznaczenia w przypadku zmiany patternu
    uint16_t lastPatternLength = 0xFFF;

    //----------------------------------
    // GUI

    hControl label[8];
    hControl bgLabel;
    hControl patternControl;
    hControl arrangementControl;
    hControl frameControl;
    hControl verticalPatternControl;
    hControl horizontalPatternControl;

    // popups
    hControl patternPopupLabel;
    hControl patternPopupTitleLabel;
    hControl param1PopupListControl;
    hControl val1PopupBar;
    hControl val2PopupBar;
    hControl val3PopupBar;
    hControl valCancelEmptyPopupBar;
    hControl valFillEmptyPopupBar;
    hControl intstrumentsFromPopupListControl;
    hControl intstrumentsToPopupListControl;
    hControl param3PopupListControl;
    hControl param2PopupListControl;

    strLabelData labelDataRed;
    strLabelData labelDataGreen;
    strLabelData labelDataMore;

    strFrameData frameData;

    int8_t selectedPlace = -1; // przytrzymany przycisk pod ekranem
    bool undoRedoOpen = 0;     // true jesli operujemy jogiem na undoRedo

    // parametry
    char cTempo[7];
    char cPattern[5];
    char cLength[5];
    char cStep[5];
    char cTitlePattern[PATTERN_NAME_LENGTH + 1];

    bool refreshAfterReleaseFx;

    uint64_t patternOccupyMap;

    //------------------------------------------------------
    // fill
    uint8_t fillState = 0;
    uint8_t undoRedoButtonReleaseBlocker =
      0; // block release after return to patternEditor default view

    int8_t fillPlace = 0;
    //
    strList fillTypeList;
    //
    strList fillScaleFilterList;
    //
    strList fillFxTypeList;
    //
    strList fillEmptyList;
    //
    strList fillStepList;
    //
    strList fillInstrumentsFromList;
    strList fillInstrumentsToList;
    //
    static constexpr int fillTextLen = 10;
    char fillText1[fillTextLen];
    char fillText2[fillTextLen];
    char fillTextDensity[10];
    char fxTypeText[2];
    //
    struct strFill
    {
        int16_t fillStep;
        int16_t type;
        int16_t from;
        int16_t to;
        int16_t param;
        int16_t density[Sequencer::fillStepEnd__];
    };
    static strFill fillData[6];
    uint8_t getFillDataIdx() const
    {
        return (isMicVolView && editParam >= EditFx1) ? (editParam + 2) : editParam;
    }
    void initExternalRamState();

    bool isMicVolView = false;
    bool toggledMicVolOnPress = false;

    // int16_t fillStep = 1;

    //-------------------------------------------------------
    // popups
    void cancelPopups();

    uint8_t getStepFx();
    int8_t getStepVol();

    uint8_t dontShowPopupsUntilButtonRelease = 0;
    uint8_t insertOnPopupHideDisabled = 0;

    uint8_t wasNotesEditBefore = 0;

    uint8_t stepButtonsState[4] = { 0, 0, 0, 0 };
    elapsedMillis stepButtonsTimer[4];

    //-------------------------------------------------------
    // pojedyncze parametry / 8 trackow
    uint8_t patternViewMode = 0; // przechowuje bitowo pokazywane parametry dla 8 trackow
    uint8_t patternViewChanged = 0;
    uint8_t selectedParams[2];
    uint8_t patternButtonReleaseActive = 0;

    void setPatternViewMode(uint8_t param);
    void changePatternViewMode(uint8_t param);

    //--------------------------------------------------------
    // powiekszona funkcjolanosc przyciskow pod ekranem - 2 strony
    const uint8_t actionButtonsPagesCount = 3;
    uint8_t actualActionButtonsPage = 0;

    void setActionButtonPage1Funct();
    void setActionButtonPage2Funct();
    void setActionButtonPage3Funct();
    void refreshActualActionButtonPage();

    void showActionButtonPage1Labels();
    void showActionButtonPage2Labels();
    void showActionButtonPage3Labels();

    //--------------------------------------------------------
    // title bar
    void showTitleBar();
    void showTitleBarPattern();
    void showActualParamOnBar(bool forceShow = false);
    void hideActualParamOnBar();

    uint8_t lastTitleBarParamValue = 0xFF;
    uint8_t lastTitleBarFx = 0xFF;
    uint8_t lastTitleBarParam = 0xFF;
    char rightTitleBarLabel[40];

    //--------------------------------------------------------
    // MATRIX PROTOTYPE (throwaway) - pads 8x4 = trigs of the selected track
    bool matrixMode = false;
    uint8_t matrixPage = 0;            // 0..3 -> steps 0-31, 32-63, 64-95, 96-127
    int8_t matrixDefaultNote = 60;     // note used when a pad turns a trig on
    uint8_t matrixDefaultInstr = 0;    // instrument used when a pad turns a trig on
    int16_t matrixLastPlayheadPad = -1;
    int16_t matrixLastPlayStep = -1;
    bool matrixFollow = false;         // page follows the playhead (Shift + page pad)
    uint64_t matrixHeldMask = 0;       // step pads currently held (bit = pad index)
    uint64_t matrixCreatedMask = 0;    // held pads that turned a trig on at press
    bool matrixHeldEdited = false;     // encoder turned while step pads were held
    void matrixEncoder(int16_t value);
    void matrixPreview(uint8_t track, uint16_t stepIdx);
    void matrixSetStepOn(Sequencer::strPattern::strTrack::strStep* step, uint16_t stepIdx);
    void matrixSetStepOff(Sequencer::strPattern::strTrack::strStep* step, uint16_t stepIdx);
    bool matrixPatternBtnConsumed = false;
    // stash of the note/instrument removed by a pad, restored on the next "on"
    int8_t matrixStashNote[Sequencer::MAXSTEP + 1];
    uint8_t matrixStashInstr[Sequencer::MAXSTEP + 1];
    int16_t matrixStashTrack = -1;
    int16_t matrixStashPattern = -1;

    void matrixEnter();
    void matrixExit();

    // list of the pad modes (Shift + Pattern), drawn with the list control of the Fill popup
    enum PadMode : uint8_t
    {
        kPadModeNormal = 0,
        kPadModeMatrix,
        kPadModeRhythm,
        kPadModeAlpha,
        kPadModeGamepad,
        kPadModeCount
    };
    bool padModeListOpen = false;
    uint8_t padModeListPos = 0;
    uint8_t padModeLast = kPadModeMatrix; // last mode used, for the session
    strList padModeList = {};
    uint8_t getPadMode() const
    {
        return matrixMode ? (uint8_t)kPadModeMatrix : melodicMode;
    }
    void padModeListShow();
    void padModeListHide();
    void padModeListMove(int16_t value);
    void padModeListConfirm();
    void padModeListPad(uint8_t pad, uint8_t state);
    void padModeListLightUp();
    bool padModeArrow(uint8_t direction);
    void showPadModeListControl();
    void hidePadModeListControl();

    // Melodic modes: one at a time, on the selected track. These functions call the current one.
    uint8_t melodicMode = 0; // a PadMode, 0 = none
    void melodicExit();
    void melodicPadEvent(uint8_t pad, uint8_t state);
    void melodicEncoder(int16_t value);
    void melodicArrow(uint8_t direction);
    void melodicShiftArrow(uint8_t direction);
    void melodicStepMove(int8_t delta);
    void melodicAfterDelete();
    void melodicLightUp();
    void melodicShowTitleBar();
    void melodicAfterUndo();
    void melodicReleaseHeld();

    // chromatic keyboard shared by the melodic modes
    int8_t keyboardBase = 48;     // lowest note, always a C
    int8_t keyboardHeldPad = -1;  // note pad held
    int8_t keyboardHeldNote = -1;
    void keyboardInitBase();
    void keyboardOctave(int8_t direction);
    void keyboardNoteOn(uint8_t pad, int8_t note);
    void keyboardNoteOff(uint8_t pad);
    void keyboardLightKey(uint8_t pad, int note, int strongNote);

    // Alphanumeric mode: the cursor is trackerPattern.actualStep
    struct AlphaHistory
    {
        uint8_t step;
        int8_t note; // content before the entry
        uint8_t instrument;
        int8_t chordSlot; // FX slot that held a chord before the entry, -1 = none
        uint8_t chordVal;
        bool wrote; // false = silence
    };
    static constexpr uint8_t kAlphaHistorySize = 64;
    AlphaHistory alphaHistory[kAlphaHistorySize] = {};
    uint8_t alphaHistoryHead = 0; // next free entry
    uint8_t alphaHistoryCount = 0;
    int16_t alphaHistoryTrack = -1;
    int16_t alphaHistoryPattern = -1;
    bool alphaZigzag = false;    // kept for the session
    int8_t alphaPending = -1;    // note heard, not written yet
    uint8_t alphaHeldGap = 0;    // gap pad held, 0 = none
    bool alphaHeldGapUsed = false;
    void alphaEnter();
    void alphaPadEvent(uint8_t pad, uint8_t state);
    int alphaNoteForPad(uint8_t row, uint8_t col);
    void alphaInscribe(bool write, int8_t note, uint8_t gap);
    void alphaBack();
    void alphaClearStep();
    void alphaToggleKeyboard();
    void alphaLightUp();
    void alphaShowTitleBar();

    // Rhythm First mode: rhythm and pitches in two passes
    static constexpr uint8_t kRhythmListSize = 64;
    bool rhythmNotesFirst = false; // order, kept for the session
    bool rhythmPitchPass = false;  // pass in progress: false = rhythm, true = pitches
    uint8_t rhythmPage = 0;
    int16_t rhythmPitchStep = -1;  // "rhythm first": note waiting for its pitch
    int8_t rhythmList[kRhythmListSize] = {}; // "notes first": pitches, for the session of the mode
    uint8_t rhythmListCount = 0;
    uint8_t rhythmListPos = 0;
    bool rhythmTakeOpen = false;  // one undo revision per rhythm take
    bool rhythmPitchOpen = false; // one undo revision per pitch pass
    bool rhythmErasing = false;   // erase pad held
    int16_t rhythmErasePos = -1;
    static constexpr uint8_t kRhythmTaps = 3;         // F6 to F8
    struct RhythmSound
    {
        uint8_t instr = 0xFF; // 0xFF = not assigned: instrument and note of the track
        int8_t note = 60;
        int8_t slice = -1; // Slice FX, -1 = none
    };
    RhythmSound rhythmTaps[kAllTracks][kRhythmTaps]; // for the session
    char rhythmTapText[kRhythmTaps][2][12] = {};
    uint8_t rhythmLastTap = 0;
    int8_t rhythmHeldTap = -1;
    int16_t rhythmHeldStep = -1; // step written by the held tap
    uint16_t rhythmHeldPattern = 0;
    uint8_t rhythmHeldTrack = 0;
    bool rhythmShownStopped = true;
    int8_t rhythmHeldTapKey() const;
    bool rhythmIsPerc(uint8_t instr);
    uint8_t rhythmSliceCount(uint8_t instr);
    bool rhythmCanPlay(uint8_t instr);
    RhythmSound rhythmTapSound(uint8_t tapIdx);
    void rhythmFillTapTexts();
    void rhythmTapJog(int8_t direction);
    void rhythmTapInstrument(int8_t direction);
    void rhythmTapAssign(const RhythmSound& sound);
    void rhythmShowTap();
    void rhythmAudition(const RhythmSound& sound);
    void rhythmWriteSound(Sequencer::strPattern::strTrack::strStep& step, const RhythmSound& sound);
    void rhythmFunctionButton(uint8_t button, uint8_t state);
    bool rhythmEraseKey(uint8_t state);
    void rhythmEnter();
    void rhythmSetPass(bool pitchPass);
    void rhythmToggleOrder();
    void rhythmTap(uint8_t button, uint8_t state);
    void rhythmUndoRedo(bool undo);
    void rhythmPadEvent(uint8_t pad, uint8_t state);
    void rhythmToggleStep(uint16_t stepIdx);
    void rhythmPitchKey(uint8_t pad, int8_t note);
    void rhythmBack();
    void rhythmSelectNote(int8_t direction);
    void rhythmSelectStep(int16_t stepIdx);
    int16_t rhythmWindowStart();
    int rhythmNoteForPad(uint8_t row, uint8_t col) const;
    void rhythmErasePassed();
    void rhythmOpenTake();
    int8_t rhythmNextNote(bool consume);
    int16_t rhythmFindNote(int16_t from, int8_t direction);
    void rhythmLightUp();
    void rhythmShowTitleBar();
    void setActionButtonRhythmFunct();
    void showActionButtonRhythmLabels();

    // Gamepad mode: the cursor is trackerPattern.actualStep, on the selected track
    int8_t gamepadNote = 60;          // next note to place, used by all the melodic modes
    uint8_t gamepadInstr = 0;         // instrument of the next note to place
    int8_t gamepadViewLow = 58;       // pitch of the bottom row of the grid
    int8_t gamepadHeldChordPad = -1;  // chord pad held: the encoder browses all the chords
    uint8_t gamepadHeldChord = 0;
    int16_t gamepadLastPlayStep = -1;
    enum GamepadMessage : uint8_t
    {
        kGamepadNoMessage = 0,
        kGamepadFxFull,
        kGamepadNoChord
    };
    uint8_t gamepadMessage = kGamepadNoMessage; // shown in the title bar until the next action
    bool gamepadAuditionOn = false;
    bool gamepadAuditionHold = false; // lasts until the release, else 250 ms
    elapsedMillis gamepadAuditionTimer;
    void gamepadEnter();
    void gamepadPadEvent(uint8_t pad, uint8_t state);
    void gamepadEncoder(int16_t value);
    void gamepadGoTo(int16_t stepIdx);
    void gamepadMove(int8_t delta);
    void gamepadSnapToNote();
    void gamepadScrollToCursor();
    bool gamepadOnNote();
    void gamepadPitch(int8_t delta);
    void gamepadToggleNote();
    void gamepadSetChord(uint8_t chord, bool newRevision);
    bool gamepadStopPreview();
    void gamepadPreview(uint8_t track, uint16_t stepIdx);
    void gamepadAudition(int8_t note);
    void padNoteOn(int8_t note, bool hold);
    void gamepadAuditionStop();
    void gamepadAfterEdit();
    void gamepadLightUp();
    void gamepadShowTitleBar();
    uint8_t gamepadInstrForTrack();
    void matrixPadEvent(uint8_t pad, uint8_t state);
    void matrixLightUp();
    uint8_t matrixLayer = 0;           // 0..11 = Trig, Vel, Micro, Chance, Roll, Gate, Pan, Rev, LP, Delay, Reverb, CC A
    int16_t matrixLastTouched = -1;    // last step pad touched (value shown in the title bar)
    char matrixTitleLeft[56];
    void matrixShowTitleBar();
    void matrixRefreshActionButtons();
    void matrixTapDrum(uint8_t state); // F5

    // Drum kit of the Matrix: tracks 1 to 4, one sound per track, on F5 to F8
    static constexpr uint8_t kMatrixKitTracks = 4;
    static constexpr uint8_t kMatrixKitLogSize = 8;
    struct MatrixKitChange // a change of sound, so that Undo / Redo also restores the kit
    {
        uint8_t track = 0xFF; // 0xFF = free entry
        uint8_t pattern = 0;
        uint8_t step = 0; // one of the steps that took the new sound
        RhythmSound before;
        RhythmSound after;
    };
    RhythmSound matrixKitSounds[kMatrixKitTracks]; // read from the notes or chosen, for the session
    MatrixKitChange matrixKitLog[kMatrixKitLogSize];
    uint8_t matrixKitLogPos = 0; // next entry to write
    char matrixKitText[kMatrixKitTracks][2][12] = {};
    int8_t matrixKitHeld = -1;         // track of the key held
    int16_t matrixKitHitStep = -1;     // step written by the held key
    Sequencer::strPattern::strTrack::strStep matrixKitHitBackup; // its content before
    bool matrixKitEdited = false;      // the sound was changed while the key is held
    uint16_t matrixKitPattern = 0;     // pattern of the gesture
    uint64_t matrixKitMask[2] = {};    // steps that follow the change of sound
    RhythmSound matrixKitBefore;       // sound at the start of the gesture
    int8_t matrixKitShownTrack = -1;   // track of the F keys on screen, -1 = not the kit
    bool matrixOnKit() const
    {
        return matrixMode && trackerPattern.actualTrack >= 0 &&
               trackerPattern.actualTrack < kMatrixKitTracks;
    }
    int8_t matrixKitHeldKey() const;
    RhythmSound matrixKitSound(uint8_t track);
    void matrixKitKey(uint8_t button, uint8_t state);
    void matrixKitJog(int8_t direction);
    void matrixKitSlice(int8_t direction);
    void matrixKitSetSound(const RhythmSound& sound);
    void matrixKitUndoRedo(bool undo);
    void matrixKitAfterUndo(bool undo);
    void matrixKitShowSound();
    void setActionButtonMatrixKitFunct();
    void showActionButtonMatrixKitLabels();
    void forgetTapSounds(); // another project is opened
    int rhythmSoundSlice(const RhythmSound& sound);
    void rhythmSoundTexts(const RhythmSound& sound, char* top, char* bottom, size_t len);
    void rhythmSoundTitle(const RhythmSound& sound, const char* key, char* out, size_t len);
    void matrixValueEncoder(int16_t value);
    void matrixChanceEncoder(int16_t value);
    void matrixRollEncoder(int16_t value);
    void matrixRollToggleFlam(uint8_t track, uint16_t stepIdx);
    void matrixGateEncoder(int16_t value);
    void matrixPanEncoder(int16_t value);
    void matrixReverseEncoder(int16_t value);
    void matrixReverseToggle(uint8_t track, uint16_t stepIdx);
    void matrixRangeFxEncoder(uint8_t fxType, int16_t maxVal, int16_t value);
    void matrixLayerPad(uint8_t row, uint8_t col);
    void matrixValidateStash();
};

extern cPatternEditor patternEditor;

#endif /* INTERFACE_PATTERNEDITOR_H_ */
