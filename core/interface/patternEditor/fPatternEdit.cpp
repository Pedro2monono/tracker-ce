#include "mtStructs.h"
#include "patternEditor/patternEditor.h"
#include <algorithm>
#include <assert.h>
#include <limits.h>
#include <mtAudioExport.h>

#include "fileManager.h"
#include "mtAudioEngine.h"
#include "mtPadBoard.h"
#include "mtPadsBacklight.h"
#include "mtSequencer.h"

#include "core/interfaceDefs.h"
#include "core/interfaceMenuPopup.h"
#include "core/interfacePopups.h"
#include "core/songTimer.h"

#include "Platform.h"
#include "TrackerImpl.h"
#include "log.h"

#include <cr_section_macros.h>

strTrackerPattern cPatternEditor::trackerPattern;
cPatternEditor::strFill cPatternEditor::fillData[6];

cPatternEditor patternEditor;
static cPatternEditor* PTE = &patternEditor;

extern strMtProject mtProject;

// pod ekranem
static void functChangePattern(uint8_t state);
static void functChangePatternLength(uint8_t state);
static void functChangePatternEditStep(uint8_t state);
static void functFill();
static void functPreview();
static void functUndo(uint8_t state);
static void functRedo(uint8_t state);

static void functExportSelection();
static void functInvert();
static void functDuplicatePattern();
static void functExpandPattern();
static void functShrinkPattern();
static void functCopyPattern();
static void functPastePattern();

static void functNamePattern();
static void functNameTrack();

static void functClockWarningPopupButtons(uint8_t button, uint8_t state);

static void functNextActionButtonPage();

// pozostale
static void functUndoRedo(uint8_t state, bool undo);
static void functUndoRedoOnLeftRight(int8_t dir);
static void functAlphaKeyboard();
static void functRhythmOrder();
static void functRhythmUndo();
static void functRhythmRedo();
static void functRhythmTap(uint8_t button, uint8_t state);
static void functMatrixTapDrum(uint8_t state);

// step buttons
static void functNote(uint8_t state);
static void functInstrument(uint8_t state);
static void functFx1(uint8_t state);
static void functFx2(uint8_t state);

// modules
static void functPattern(uint8_t state);

static void functSwitchModule(uint8_t button);

// fill
static void functFillCancel();
static void functFillApply();
static void functFillAction1();
static void functFillAction2();
static void functFillAction3();
static void functFillAction4();
static void functFillAction5();
static void functFillAction6();

// export selection
static void functAutoNameKeyboard();
static void functCancelKeyboard();
static void functConfirmExport();
static void functConfirmExportLoad();
static void functEnterKeyExport();
static void functLeftKeyboard();
static void functRightKeyboard();
static void functUpKeyboard();
static void functDownKeyboard();
static void functDeleteKeyboard();
static void functInsertKeyboard();

static void functOverwriteExportFile();
static void functCancelOverwriteExportFile();

static void functConfirmNamePattern();
static void functConfirmNameTrack();

static void functLeft();
static void functRight();
static void functUp();
static void functDown();

static void functPlayAction();
static void functRecAction(uint8_t);

static void functShift(uint8_t state);

static void functInsertHome(uint8_t state);
static void functCopyPaste(uint8_t state);
static void functDeleteBackspace(uint8_t state);

static void functMiniMiddle(uint8_t state);

static void functEncoder(int16_t value);

static void functPads(uint8_t pad, uint8_t state, int16_t velo);

static void functMenu(uint8_t state);

// muty
static void functMuteTrack(uint8_t button, uint8_t state);
static void functRecArmTrack(uint8_t button, uint8_t state);

//--------------------------------------------
static uint8_t getSelectedElement();

char getHexFromInt(int16_t val, uint8_t index);

enum moveDirection
{
    moveUp = 0,
    moveDown,
    moveRight,
    moveLeft
};
static const uint8_t arrangementDirection[3][4] = {
    { moveUp, moveDown, moveRight, moveLeft },
    { moveUp, moveDown, moveRight, moveLeft },
    { moveLeft, moveRight, moveDown, moveUp },
};

//------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------
//------------------------------------------------------------------------------------------------
cPatternEditor::cPatternEditor()
{
    seq = nullptr;
    lastPatternPosition = 0;
}

void cPatternEditor::initExternalRamState()
{
    trackerPattern.init();
    memset(fillData, 0, sizeof(fillData));
    for (size_t i = 0; i < sizeof(fillData) / sizeof(fillData[0]); i++)
    {
        fillData[i].density[Sequencer::fillStepRandom] = Sequencer::MAX_FILL_DENSITY / 2;
        fillData[i].density[Sequencer::fillStepByStep] = 1;
        fillData[i].density[Sequencer::fillStepEuclidean] = 3;
        fillData[i].fillStep = Sequencer::fillStepByStep;
    }
    fillData[5].from = 50;
    fillData[5].to = 50;
}

elapsedMillis patternRefreshTimer;
elapsedMillis playheadBlinkTimer;

void cPatternEditor::update()
{
    // zarzadznie renderowaniem zaznaczenia ---------------------------
    uint8_t managerStatus = newFileManager.getStatus();

    if (managerStatus == fmExportSoundEnd)
    {
        newFileManager.clearStatus();

        endExportSelection();

        interfaceGlobals.refreshFileExplorer = true;
    }
    else if (managerStatus == fmImportSamplesEnd)
    {
        ip->unblockAllInputs();
        newFileManager.clearStatus();

        interfaceGlobals.refreshFileExplorer = true;

        uint8_t button = interfaceButtonSampleLoad;
        PTE->firstFreeInstrumentSlotFound++;
        // The handler reads the options through a uint32_t pointer.
        uint32_t slot = static_cast<uint8_t>(PTE->firstFreeInstrumentSlotFound);
        PTE->eventFunct(eventSwitchModule, PTE, &button, &slot);
    }
    else if (managerStatus >= fmLoadEnd && managerStatus < fmError) // 	lapie cala reszte Endow
    {
        ip->unblockAllInputs();
        newFileManager.clearStatus();
        start(0);
    }
    else if (managerStatus >= fmError) // a tu wszelakie errory
    {
        ip->unblockAllInputs();
        newFileManager.clearStatus();
        start(0);
    }

    // cala reszta  wymagajaca odwiezania -----------------------------------
    if (patternRefreshTimer < 20)
    {
        return;
    }

    patternRefreshTimer = 0;

    if (gamepadAuditionOn && !gamepadAuditionHold && gamepadAuditionTimer > 250)
    {
        gamepadAuditionStop();
    }

    if (refreshAfterReleaseFx == true)
    {
        refreshAfterReleaseFx = false;
        lightUpPadBoard();
    }

    // opozniania pokazywania step popupow
    for (uint8_t i = 0; i < 4; i++)
    {
        if (mtPopups.getStepPopupState() == stepPopupNone && PTE->stepButtonsState[i] == 1 &&
            (i == 0 ? stepButtonsTimer[i] > kStepNotePopupShowDelay
                    : stepButtonsTimer[i] > kStepPopupShowDelay))
        {
            switch (i)
            {
                case 0:
                {
#ifdef TRACKER_MINI
                    // just do nothing
#else
                    showNotePopup();
#endif
                }
                break;
                case 1: showInstrumentPopup(); break;
                case 2: showFx1Popup(); break;
                case 3: showFx2Popup(); break;
            }
        }
    }

    // Shift or a popup took the F keys over: the release of a kit key did not reach it
    if (matrixKitHeld >= 0 && matrixKitHeldKey() < 0)
    {
        matrixKitHeld = -1;
        matrixKitShownTrack = -2; // redraws the F keys below
        if (matrixMode)
            matrixShowTitleBar();
    }

    // Shift or a popup took the F keys over: the release of a rhythm tap did not reach it
    if (rhythmHeldTap >= 0 && rhythmHeldTapKey() < 0)
    {
        const uint8_t btn = interfaceButton5 + rhythmHeldTap;
        rhythmHeldTap = -1;
        rhythmHeldStep = -1;
        if (melodicMode == kPadModeRhythm)
        {
            if (!buttons->isButtonPressed(interfaceButtonShift))
            {
                display.setControlColors(label[btn], display.getTheme().activeLabelsColors);
                display.refreshControl(label[btn]);
            }
            melodicShowTitleBar();
        }
    }

    // the F keys of the Matrix depend on the track (kit on tracks 1 to 4)
    if (matrixMode && matrixKitShownTrack != (matrixOnKit() ? trackerPattern.actualTrack : -1) &&
        mtPopups.getStepPopupState() == stepPopupNone &&
        !buttons->isButtonPressed(interfaceButtonShift))
    {
        matrixRefreshActionButtons();
    }

    showPattern(0, buttons->isButtonPressed(interfaceButtonShift));

    readPatternState();

    if (sequencer.isStop())
    {
        rhythmTakeOpen = false; // the next take gets its own undo revision

        // MATRIX PROTOTYPE: remove the playhead LED once the transport stops
        if ((matrixMode && matrixLastPlayheadPad >= 0) ||
            (melodicMode != 0 && gamepadLastPlayStep >= 0))
        {
            lightUpPadBoard();
        }

        // jesli ostatnio bylo odtwarzane zaznaczenie to cofnij playhed na 0
        const uint8_t maxTrackIdx = getProjectMaxTracks() - 1;
        if (trackerPattern.playheadStartTrack > 0 || trackerPattern.playheadEndTrack != maxTrackIdx)
        {
            trackerPattern.playheadStartTrack = 0;
            trackerPattern.playheadEndTrack = maxTrackIdx;
            trackerPattern.playheadPosition = 0;
            refreshPattern();
        }
        return;
    }

    showLength();

    // MATRIX PROTOTYPE: the pads follow the playhead even when it is off screen
    if (matrixMode && mtPopups.getStepPopupState() == stepPopupNone && fillState == 0 &&
        sequencer.ptrPlayer->track[trackerPattern.actualTrack].actual_pos != matrixLastPlayStep)
    {
        matrixLightUp();
    }

    if (melodicMode != 0 && mtPopups.getStepPopupState() == stepPopupNone && fillState == 0 &&
        sequencer.ptrPlayer->track[trackerPattern.actualTrack].actual_pos != gamepadLastPlayStep)
    {
        melodicLightUp();
    }

    if (melodicMode == kPadModeRhythm)
    {
        rhythmErasePassed();
    }

    if (!refreshPlayheadOnScreen() && editMode)
    {
        return;
    }

    if (mtPopups.getStepPopupState() != stepPopupNone)
    {
        return;
    }

    if (sequencer.isPlayingSelectionLooped() && sequencer.isLoopSelectionSingleRow())
    {
        if (playheadBlinkTimer > 500)
        {
            playheadBlinkTimer = 0;
            trackerPattern.showPlayhead = !trackerPattern.showPlayhead;
        }
        else
        {
            return;
        }
    }
    else
    {
        if (trackerPattern.showPlayhead == true &&
            trackerPattern.playheadPosition == lastPatternPosition)
        {
            return;
        }
        trackerPattern.showPlayhead = true;
    }

    if (!sequencer.isStop())
    {
        lightUpPadBoard();
    }

    refreshPattern();
    lastPatternPosition = trackerPattern.playheadPosition;
}

void cPatternEditor::start(uint32_t options)
{
    (void)options;

    moduleRefresh = 1;
    patternButtonReleaseActive = 0;

    undoRedoButtonReleaseBlocker = 1;

    if (fillState)
    {
        fillState = 0;
        PTE->hideFillPopup();
    }

    trackerPattern.stepDevider = (mtProject.values.patternDiv + 1);
    trackerPattern.tracksCount = getProjectMaxTracks();

    trackerPattern.showTrackNames = true;
    for (int nameIdx = 0; nameIdx < 16; nameIdx++)
    {
        trackerPattern.tracksNames[nameIdx] =
          nameIdx < kSampleTracks ? &mtProject.values.TrackNames[nameIdx][0]
                                  : &mtProject.values.midiTrackNames[nameIdx - kSampleTracks][0];
    }

    switch (mtConfig.general.patternInfo)
    {
        case 0: songTimer.show(); break;
        case 1: songTimer.hide(); break;
        default:
            trackerPattern.showTrackNames = false;
            songTimer.hide();
            break;
    }

    readPatternState();
    refreshPattern();

    setSwitchModuleFunct();

    showDefaultScreen();
    setDefaultScreenFunct();

    refreshEditState();

    focusOnPattern();
}

void cPatternEditor::stop()
{
    if (mtPopups.isNoteKeyboardPopupActive())
    {
        mtPopups.toggleNoteKeyboardPopup();
    }

    refreshLastUsedInstrument();

    undoRedoOpen = 0; // na wszelki

    if (sequencer.isPlayingSelectionLooped())
    {
        sequencer.stop();
    }

    sequencer.stopManualNotes();
    sequencer.sequencialSwitch_Reset();
    sequencer.setOnGlobalStep(nullCallback);

    newFileManager.autosaveProjectStruct_ASAP();

    if (fillState)
    {
        fillState = 0;
    }

    padModeListHide();
    matrixMode = false; // MATRIX PROTOTYPE: leaving the module leaves the sub-mode
    gamepadAuditionStop();
    melodicMode = 0;

    padsBacklight.clearGlobalPads(1, 1, 1);

    mtPopups.hideInfoPopup();
    mtPopups.hideProgressPopup();

    moduleRefresh = 0;
}

void cPatternEditor::hideControlsUnderMiniMenu()
{
    int trackStart = trackerPattern.firstVisibleTrack + 1;
    int trackEnd = 3;

    if (patternViewMode > 0)
    {
        trackStart = 2;
        trackEnd = 6;
    }

    trackEnd = std::min<int>(trackEnd, getProjectMaxTracks());

    for (; trackStart < trackEnd; trackStart++)
    {
        for (int row = 2; row < 14; row++)
        {
            trackerPattern.track[trackStart].row[row].note[0] = 0;
            trackerPattern.track[trackStart].row[row].instr[0] = 0;
            trackerPattern.track[trackStart].row[row].fx[0][0] = 0;
            trackerPattern.track[trackStart].row[row].fx[1][0] = 0;
        }
    }
    display.refreshControl(patternControl);
}

void cPatternEditor::setDefaultScreenFunct()
{
    // funkcje
    ip->clearAllPots();

    ip->setButtonObj(interfaceButtonPlay, buttonPress, functPlayAction);
    ip->setButtonObj(interfaceButtonCopy, functCopyPaste);
    ip->setButtonObj(interfaceButtonInsert, functInsertHome);
    ip->setButtonObj(interfaceButtonDelete, functDeleteBackspace);

    ip->setButtonObj(interfaceButtonRec, functRecAction);
    ip->setButtonObj(interfaceButtonShift, functShift);

    ip->setButtonObj(interfaceButtonLeft, buttonPress, functLeft);
    ip->setButtonObj(interfaceButtonRight, buttonPress, functRight);
    ip->setButtonObj(interfaceButtonUp, buttonPress, functUp);
    ip->setButtonObj(interfaceButtonDown, buttonPress, functDown);

    ip->setButtonObj(interfaceButtonNote, functNote);
    ip->setButtonObj(interfaceButtonInstr, functInstrument);
    // ip->setButtonObj(interfaceButtonVol, functVolume);
    ip->setButtonObj(interfaceButtonVol, functFx1);
    ip->setButtonObj(interfaceButtonFx, functFx2);

    ip->setButtonObj(interfaceButtonPattern, functPattern);

    //	ip->setButtonObj(interfaceButton6, functRamTest);
    //	ip->setButtonObj(interfaceButton2, functChangePatternEditStep);

    // ip->setButtonObj(interfaceButton4, buttonPress, functFill);
    // ip->setButtonObj(interfaceButton5, buttonPress, functRandom);
    // ip->setButtonObj(interfaceButton6, buttonPress, functInvert);
    // ip->setButtonObj(interfaceButton7, buttonPress, functUndo);

    ip->setPotObj(interfacePot0, functEncoder);

    ip->setButtonObj(interfaceButtonMiniMiddle, functMiniMiddle);

    ip->setPadsGlobal(functPads);
}

void cPatternEditor::setSwitchModuleFunct()
{
    ip->setButtonObj(interfaceButtonParams, buttonPress, functSwitchModule);
    ip->setButtonObj(interfaceButtonPerformance, buttonPress, functSwitchModule);
    ip->setButtonObj(interfaceButtonFile, buttonPress, functSwitchModule);
    ip->setButtonObj(interfaceButtonConfig, buttonPress, functSwitchModule);
    ip->setButtonObj(interfaceButtonMaster, buttonPress, functSwitchModule);
    ip->setButtonObj(interfaceButtonSamplePlay, buttonPress, functSwitchModule);
    ip->setButtonObj(interfaceButtonSampleEdit, buttonPress, functSwitchModule);
    ip->setButtonObj(interfaceButtonSampleRec, buttonPress, functSwitchModule);
    ip->setButtonObj(interfaceButtonSampleLoad, buttonPress, functSwitchModule);
    ip->setButtonObj(interfaceButtonSong, buttonPress, functSwitchModule);
    ip->setButtonObj(interfaceButtonGame, buttonPress, functSwitchModule);

    ip->setButtonObj(interfaceButtonMiniMenu, functMenu);
}

//==============================================================================================================
// odswiezanie paternu do uzywania w zewnetrznych modulach typu midi
void cPatternEditor::refreshPatternFromOutsideModule()
{
    if (!moduleRefresh)
        return;

    if (sequencer.isRec())
        return;

    refreshPattern();
}

//==============================================================================================================
// odswiezanie trybu edycji do uzywania w zewnetrznych modulach typu seq
void cPatternEditor::refreshEditStateFromOutsideModule()
{
    if (!moduleRefresh)
        return;

    refreshEditState();
}

//==============================================================================================================
// przeniesienie danych z sekewncji  do struktury wyswietlania
void cPatternEditor::refreshPattern()
{
    seq = sequencer.getPatternToUI();
    trackerPattern.tracksCount = getProjectMaxTracks();
    trackerPattern.patternLength = seq->track[0].length + 1;
    trackerPattern.selectedParam = editParam;

    //----------------------------------------------------------------------------
    // disable part of the pattern when needed

    if (fillState == 0)
    {
        trackerPattern.popupMode &= ~(1);
    }
    if (mtPopups.getStepPopupState() == stepPopupNone)
    {
        trackerPattern.popupMode &= ~(2 | 4);
        if (padModeListOpen)
        {
            trackerPattern.popupMode |= 2; // the mode list covers the right side
        }
    }

    //----------------------------------------------------------------------------
    // handle selection and playhead

    // In green mode the cursor sticks to the playhead during playback. The melodic modes need it
    // free, as in red mode, except the rhythm pass where the screen follows the taps.
    const bool freeCursor =
      melodicMode != 0 && !(melodicMode == kPadModeRhythm && !rhythmPitchPass);

    if (editMode == 0 && !freeCursor) // green mode
    {
        if (sequencer.isPlayingSelectionLooped())
        {
            trackerPattern.actualStep = trackerPattern.playheadPosition;
            trackerPattern.selectState = 1;
        }
        else if (sequencer.isPlayingSelection())
        {
            trackerPattern.playheadStartTrack = trackerPattern.selectStartTrack;
            trackerPattern.playheadEndTrack = trackerPattern.selectEndTrack;
        }
        else if (sequencer.isPlay())
        {
            trackerPattern.selectState = 1;
            trackerPattern.playheadStartTrack = 0;
            trackerPattern.playheadEndTrack = getProjectMaxTracks() - 1;
            trackerPattern.actualStep = trackerPattern.playheadPosition;
        }
        else if (!sequencer.isPlay())
        {
            if (trackerPattern.actualStep > trackerPattern.patternLength - 1)
            {
                trackerPattern.actualStep = 0;
            }
        }
    }
    else // red mode
    {
        if (sequencer.isPlayingSelectionLooped())
        {
        }
        else if (sequencer.isPlayingSelection())
        {
            trackerPattern.playheadStartTrack = trackerPattern.selectStartTrack;
            trackerPattern.playheadEndTrack = trackerPattern.selectEndTrack;
        }
        else if (sequencer.isPlay())
        {
            trackerPattern.playheadStartTrack = 0;
            trackerPattern.playheadEndTrack = getProjectMaxTracks() - 1;
        }
        else if (!sequencer.isPlay())
        {
            if (trackerPattern.actualStep > trackerPattern.patternLength - 1)
            {
                trackerPattern.actualStep = 0;
            }
        }
    }

    //----------------------------------------------------------------------------
    // disable the selection if changes have been detected

    if (lastPatternNumber != mtProject.values.actualPattern ||
        lastPatternLength != seq->track[0].length)
    {
        lastPatternNumber = mtProject.values.actualPattern;
        lastPatternLength = seq->track[0].length;

        if (trackerPattern.selectState == 2) // konczenie i dezaktywacja zaznaczania
        {
            PTE->isSelectingNow = 0;
            PTE->trackerPattern.selectColumn = 0;
            PTE->trackerPattern.selectState = 1;
        }
    }

    //----------------------------------------------------------------------------
    // alternative arrangement calculations

    int16_t patternPosition = trackerPattern.actualStep;

    if (mtConfig.general.patternArrangement == 2)
    {
        if (trackerPattern.middleVisibleStep + 6 < trackerPattern.actualStep)
        {
            trackerPattern.middleVisibleStep = trackerPattern.actualStep - 6;
        }
        else if (trackerPattern.middleVisibleStep - 5 > trackerPattern.actualStep)
        {
            trackerPattern.middleVisibleStep = trackerPattern.actualStep + 5;
        }
        else if (editMode == 0 && !freeCursor && sequencer.isPlay() &&
                 !sequencer.isPlayingSelection())
        {
            if (trackerPattern.actualStep > trackerPattern.middleVisibleStep &&
                trackerPattern.actualStep < seq->track[0].length - 5)
            {
                trackerPattern.middleVisibleStep = trackerPattern.actualStep;
            }
        }

        patternPosition = trackerPattern.middleVisibleStep;
    }
    else
    {
        trackerPattern.middleVisibleStep = trackerPattern.actualStep;
    }

    for (uint8_t trackIdx = 0; trackIdx < kAllTracks; trackIdx++)
    {
        // sprawdzanie mutow
        trackerPattern.inactive[trackIdx] = isSampleTrack(trackIdx)
                                              ? mtProject.values.trackMute[trackIdx]
                                              : mtProject.values.midiTrackMute[trackIdx % 8];

        for (uint8_t rowIdx = 0; rowIdx < 15; rowIdx++)
        {
            strTrackerPattern::strTracks::strRow& row = trackerPattern.track[trackIdx].row[rowIdx];

            int16_t seqStepIdx = patternPosition - 7 + rowIdx;

            bool emptyStep = false;

            if (seqStepIdx < 0)
            {
                if (mtConfig.general.patternArrangement == PatternArrangement::kVerticalRevolver)
                {
                    seqStepIdx = trackerPattern.patternLength +
                                 ((seqStepIdx + 1) % trackerPattern.patternLength) - 1;
                }
                else
                {
                    emptyStep = true;
                }
            }
            else if (seqStepIdx >= trackerPattern.patternLength)
            {
                if (mtConfig.general.patternArrangement == PatternArrangement::kVerticalRevolver)
                {
                    seqStepIdx = seqStepIdx % trackerPattern.patternLength;
                }
                else
                {
                    emptyStep = true;
                }
            }

            if (emptyStep)
            {
                row.note[0] = 0;
                row.note[1] = 0;
                row.note[2] = 0;
                row.note[3] = 0;
                row.note[4] = 0;
                row.instr[0] = 0;
                row.instr[1] = 0;
                row.instr[2] = 0;
                row.instr[3] = 0;
                row.fx[0][0] = 0;
                row.fx[0][1] = 0;
                row.fx[0][2] = 0;
                row.fx[0][3] = 0;
                row.fx[0][4] = 0;
                row.fx[1][0] = 0;
                row.fx[1][1] = 0;
                row.fx[1][2] = 0;
                row.fx[1][3] = 0;
                row.fx[1][4] = 0;
                continue;
            }

            bool showInstrument = false;
            Sequencer::strPattern::strTrack::strStep& seqStep =
              seq->track[trackIdx].step[seqStepIdx];

            if (seqStep.note >= 0)
            {
                const char* noteName =
                  (mtConfig.general.noteDisplayMode == NoteDisplayMode::kNoteDisplayTraditional)
                    ? mtNotesTraditional[seqStep.note]
                    : mtNotes[seqStep.note];
                row.note[0] = noteName[0];
                row.note[1] = noteName[1];
                row.note[2] = noteName[2];
                row.note[3] = noteName[3];
                row.note[4] = noteName[4];
                showInstrument = true;
            }
            else if (seqStep.note == Sequencer::STEP_NOTE_OFF_DEFAULT)
            {
                row.note[0] = 'O';
                row.note[1] = 'F';
                row.note[2] = 'F';
                row.note[3] = 0;
                showInstrument = false;
            }
            else if (seqStep.note == Sequencer::STEP_NOTE_OFF_CUT)
            {
                row.note[0] = 'C';
                row.note[1] = 'U';
                row.note[2] = 'T';
                row.note[3] = 0;
                showInstrument = false;
            }
            else if (seqStep.note == Sequencer::STEP_NOTE_OFF_FADE)
            {
                row.note[0] = 'F';
                row.note[1] = 'A';
                row.note[2] = 'D';
                row.note[3] = 0;
                showInstrument = false;
            }
            else // (seqStep.note == Sequencer::STEP_NOTE_EMPTY) or trash value
            {
                row.note[0] = '-';
                row.note[1] = '-';
                row.note[2] = '-';
                row.note[3] = 0;
                if (seqStep.instrument >= kSampleInstrumentsCount)
                {
                    showInstrument = true;
                }
            }

            //--------------------------------------------------------------------------------------------
            if (showInstrument)
            {
                if (seqStep.instrument >= SYNTH_INSTRUMENTS_START_IDX)
                {
                    row.instr[0] = 'S';
                    row.instr[1] = 49 + (seqStep.instrument - SYNTH_INSTRUMENTS_START_IDX);
                    row.instr[2] = 0;
                    row.instr[3] = 0;
                }
                else if (seqStep.instrument >= MIDI_INSTRUMENTS_START_IDX)
                {
                    char inst0 = (seqStep.instrument - kSampleInstrumentsCount + 1) / 10;
                    char inst1 = (seqStep.instrument - kSampleInstrumentsCount + 1) % 10;

                    row.instr[0] = 'M';
                    row.instr[1] = inst0 + 48;
                    row.instr[2] = inst1 + 48;
                    row.instr[3] = 0;
                }
                else // normal instr
                {
                    char inst0 = (seqStep.instrument + 1) / 10;
                    char inst1 = (seqStep.instrument + 1) % 10;

                    row.instr[0] = inst0 + 48;
                    row.instr[1] = inst1 + 48;
                    row.instr[2] = 0;
                    row.instr[3] = 0;
                }
            }
            else
            {
                row.instr[0] = '-';
                row.instr[1] = '-';
                row.instr[2] = 0;
                row.instr[3] = 0;
            }

            //--------------------------------------------------------------------------------------------

            if (isMicVolView)
            {
                if (seqStep.micromove >= 0)
                {
                    row.fx[0][0] = 'm';
                    sequencer.makeFxValLabelWithAlgin(&row.fx[0][1],
                                                      4,
                                                      sequencer.fx.FX_TYPE_MICROMOVE,
                                                      seqStep.micromove,
                                                      Sequencer::fxValLabelAlign_right);
                }
                else
                {
                    row.fx[0][0] = 'm';
                    row.fx[0][1] = '-';
                    row.fx[0][2] = '-';
                    row.fx[0][3] = '-';
                    row.fx[0][4] = 0;
                }

                if (seqStep.volume >= 0)
                {
                    row.fx[1][0] = 'V';
                    sequencer.makeFxValLabelWithAlgin(&row.fx[1][1],
                                                      4,
                                                      sequencer.fx.FX_TYPE_VOLUME,
                                                      seqStep.volume,
                                                      Sequencer::fxValLabelAlign_right);
                }
                else if (seqStep.volume == Sequencer::STEP_VELO_OFF)
                {
                    row.fx[1][0] = '!';
                    row.fx[1][1] = 'O';
                    row.fx[1][2] = 'F';
                    row.fx[1][3] = 'F';
                    row.fx[1][4] = 0;
                }
                else
                {
                    row.fx[1][0] = 'V';
                    row.fx[1][1] = '-';
                    row.fx[1][2] = '-';
                    row.fx[1][3] = '-';
                    row.fx[1][4] = 0;
                }
            }
            else
            {
                uint8_t type_temp = (seqStep.fx[1].type != 0) ? interfaceGlobals.fxIdToName(seqStep.fx[1].type) : 0;
                if (type_temp > 0 && type_temp < FX_COUNT)
                {
                    row.fx[0][0] = 0;
                    row.fx[0][1] = 0;
                    row.fx[0][2] = 0;

                    row.fx[0][0] = interfaceGlobals.fxNames[type_temp][0];

                    sequencer.makeFxValLabelForSeqStep(&row.fx[0][1], 4, 1, trackIdx, seqStepIdx);
                }
                else
                {
                    row.fx[0][0] = '-';
                    row.fx[0][1] = '-';
                    row.fx[0][2] = '-';
                    row.fx[0][3] = '-';
                }
                //--------------------------------------------------------------------------------------------
                type_temp = (seqStep.fx[0].type != 0) ? interfaceGlobals.fxIdToName(seqStep.fx[0].type) : 0;
                if (type_temp > 0 && type_temp < FX_COUNT)
                {
                    row.fx[1][0] = 0;
                    row.fx[1][1] = 0;
                    row.fx[1][2] = 0;

                    row.fx[1][0] = interfaceGlobals.fxNames[type_temp][0];

                    sequencer.makeFxValLabelForSeqStep(&row.fx[1][1], 4, 0, trackIdx, seqStepIdx);
                }
                else
                {
                    row.fx[1][0] = '-';
                    row.fx[1][1] = '-';
                    row.fx[1][2] = '-';
                    row.fx[1][3] = '-';
                }
            }
        }
    }

    if (mtMenuPopup.isPopupVisible())
    {
        hideControlsUnderMiniMenu();
        return;
    }

    display.refreshControl(patternControl);
}

void cPatternEditor::showFxInfo()
{
    showActualParamOnBar();

    // "wylaczone" przez wykomentowanie

    //	if(editParam < 2) return;
    //	if(editMode == 0) return;
    //
    //	debugLog.setMaxLineCount(1);
    //
    //	seq = sequencer.getPatternToUI();
    //	uint8_t type_temp  =
    // interfaceGlobals.fxIdToName(seq->track[trackerPattern.actualTrack].step[trackerPattern.actualStep].fx[1-(editParam-2)].type);
    //	if(type_temp > 0 && type_temp < FX_MAX)
    //	{
    //		debugLog.addLine(&interfaceGlobals.fxNames[type_temp][0]);
    //	}
}

char getHexFromInt(int16_t val, uint8_t index)
{

    int16_t retVal;
    if (index == 0)
    {
        retVal = val % 16;
    }
    else
    {
        retVal = val / (16 * index);
    }

    if (retVal < 10)
    {
        return retVal + 48;
    }
    else if (retVal < 16)
    {
        return retVal + 97 - 10;
    }
    else
    {
        return 0;
    }
}

// odczytywanie dlugosci i pozycji odtwarzania aktualnej sekewncji
void cPatternEditor::readPatternState()
{
    seq = sequencer.getPatternToUI();

    trackerPattern.patternLength = seq->track[0].length + 1;
    trackerPattern.playheadPosition = sequencer.getActualPos();
}

uint8_t cPatternEditor::getStepFx()
{
    uint8_t selectedFx = 0;

    uint8_t fx_index = PTE->editParam == EditFx1 ? 1 : 0;

    uint8_t fx_type = interfaceGlobals.fxIdToName(sequencer.getPatternToUI()
                                                    ->track[trackerPattern.actualTrack]
                                                    .step[trackerPattern.actualStep]
                                                    .fx[fx_index]
                                                    .type);

    if (fx_type < FX_COUNT - FX_COUNT_HIDDEN_FXes)
        selectedFx = fx_type;

    if (selectedFx == 0)
        selectedFx = getPreviousUsedFx();

    return selectedFx;
}

int8_t cPatternEditor::getStepVol()
{
    //	int8_t show_vol =
    // sequencer.getPatternToUI()->track[trackerPattern.actualTrack].step[trackerPattern.actualStep].velocity;
    int8_t show_vol = -1;

    if (show_vol < 0)
        return -1;

    return mapClamped<int>(show_vol, 0, 127, 0, 47);
}

void cPatternEditor::onMaxTracksChanged(uint8_t maxTracks)
{
    trackerPattern.tracksCount = maxTracks;
    trackerPattern.actualTrack = static_cast<int8_t>(
      std::min<int>(std::max<int>(trackerPattern.actualTrack, 0), maxTracks - 1));

    if (trackerPattern.selectState == 2 && (trackerPattern.selectStartTrack >= maxTracks ||
                                            trackerPattern.selectEndTrack >= maxTracks))
    {
        trackerPattern.selectState = 1;
        trackerPattern.selectColumn = 0;
        isSelectingNow = 0;
    }

    trackerPattern.selectStartTrack = static_cast<int8_t>(
      std::min<int>(std::max<int>(trackerPattern.selectStartTrack, 0), maxTracks - 1));
    trackerPattern.selectEndTrack = static_cast<int8_t>(
      std::min<int>(std::max<int>(trackerPattern.selectEndTrack, 0), maxTracks - 1));

    if (trackerPattern.playheadStartTrack >= maxTracks ||
        trackerPattern.playheadEndTrack >= maxTracks)
    {
        trackerPattern.playheadStartTrack = 0;
        trackerPattern.playheadEndTrack = maxTracks - 1;
    }

    focusOnActual();
}

// focusowanie trackow na kursorze, jesli jest poza ekranem
void cPatternEditor::focusOnActual()
{
    const int maxTracks = getProjectMaxTracks();
    const int columnCounts = patternViewMode > 0 ? 8 : 4;
    const int visibleCols = std::min<int>(columnCounts, maxTracks);

    if (trackerPattern.actualTrack >= trackerPattern.firstVisibleTrack + visibleCols)
    {
        trackerPattern.firstVisibleTrack = trackerPattern.actualTrack - (visibleCols - 1);
    }
    else if (trackerPattern.actualTrack < trackerPattern.firstVisibleTrack)
    {
        trackerPattern.firstVisibleTrack = trackerPattern.actualTrack;
    }

    const int maxFirstVisible = std::max<int>(0, maxTracks - visibleCols);
    trackerPattern.firstVisibleTrack =
      clamp<int8_t>(trackerPattern.firstVisibleTrack, 0, maxFirstVisible);
}

void cPatternEditor::moveCursorByStep()
{
    moveCursorByStep(0);
}

void cPatternEditor::moveCursorByStep(uint8_t val)
{
    if (mtProject.values.patternEditStep + val <= 0)
        return;

    int16_t patternLength = sequencer.getPatternToUI()->track[0].length;

    if (trackerPattern.actualStep + mtProject.values.patternEditStep + val <= patternLength)
    {
        trackerPattern.actualStep += mtProject.values.patternEditStep + val;
    }
    else
    {
        // The move can be longer than the pattern, as after pasting a tall block into a
        // short pattern, so wrapping once is not enough.
        trackerPattern.actualStep =
          (trackerPattern.actualStep + mtProject.values.patternEditStep + val) %
          (patternLength + 1);
    }

    PTE->trackerPattern.selectState = 1;
    PTE->trackerPattern.selectColumn = 0;
    PTE->isSelectingNow = 0;
}

void cPatternEditor::moveCursorByStepParallel()
{
    if (!isMultiSelectionOnOneLine())
    {
        moveCursorByStep();
        return;
    }

    if (mtProject.values.patternEditStep <= 0)
        return;

    int16_t patternLength = sequencer.getPatternToUI()->track[0].length;

    if (trackerPattern.actualStep + mtProject.values.patternEditStep <= patternLength)
    {
        trackerPattern.actualStep += mtProject.values.patternEditStep;
    }
    else
    {
        trackerPattern.actualStep =
          (trackerPattern.actualStep + mtProject.values.patternEditStep) % (patternLength + 1);
    }
    PTE->trackerPattern.selectStartStep = trackerPattern.actualStep;
    PTE->trackerPattern.selectEndStep = trackerPattern.actualStep;

    PTE->trackerPattern.selectState = 2;
    PTE->trackerPattern.selectColumn = 0;
    PTE->isSelectingNow = 0;
}

void cPatternEditor::cancelPopups()
{
    padModeListHide(); // any other button closes the mode list without changing the mode

    uint8_t popup_type = mtPopups.getStepPopupState();
    if (popup_type != stepPopupNone)
    {
        if (PTE->editMode == 1 && !fillState && !insertOnPopupHideDisabled)
        {
            switch (popup_type)
            {
                case stepPopupNote:
                    if (!isMultiSelection())
                    {
                        sendSelection();
                        sequencer.setSelectionNote(mtProject.values.lastUsedNote);
                    }
                    break;
                case stepPopupFx:
                    if (!isMultiSelection())
                    {
                        uint8_t fx_index = PTE->editParam == EditFx1 ? 1 : 0;

                        // uint8_t fx_name = interfaceGlobals.fxIdToName(
                        //		sequencer.getPatternToUI()->track[trackerPattern.actualTrack].step[trackerPattern.actualStep].fx[fx_index].type);
                        // if (fx_name > 0 && fx_name < FX_COUNT-FX_COUNT_HIDDEN_FXes) // tylko
                        // jesli na stepie jest juz jakis fx
                        //{
                        sendSelection();
                        sequencer.setSelectionFxType(fx_index,
                                                     interfaceGlobals.fxIDs[getPreviousUsedFx()]);
                        // todo: dostęp do interfaceGlobals.fxIDs w ten sposób może być
                        // niebezpieczny, lepiej użyć fxIdToName i odwrotnej
                        //}
                    }
                    break;
                case stepPopupInstr:
                case stepPopupOnlyMidiInstr:
                case stepPopupOnlySynthAndMidiInstr:
                {
                    sendSelection();
                    sequencer.setSelectionInstrument(mtProject.values.lastUsedInstrument);
                }
                break;

                default: break;
            }
        }

        mtPopups.hideStepPopups();
        setDefaultScreenFunct();
        showDefaultScreen();
        refreshEditState();

        if (mtConfig.general.patternInfo == 0)
        {
            songTimer.show();
        }
        else
        {
            // schowaj timer w przypadku wychodzenia z note popup
            songTimer.hide();
        }

        // wylacz ukrywanie czesci patternu pod popupem
        PTE->trackerPattern.popupMode &= ~(2 | 4);

        // MATRIX PROTOTYPE (D-14): stay in Matrix mode after closing a native popup
        if (matrixMode && !fillState)
        {
            matrixHeldMask = 0;
            matrixCreatedMask = 0;
            matrixHeldEdited = false;
            matrixShowTitleBar();
            lightUpPadBoard();
        }
        if (melodicMode != 0 && !fillState)
        {
            melodicReleaseHeld();
            // the instrument chosen in the native list becomes the one of the next notes
            if (popup_type == stepPopupInstr || popup_type == stepPopupOnlyMidiInstr ||
                popup_type == stepPopupOnlySynthAndMidiInstr)
            {
                gamepadInstr = mtProject.values.lastUsedInstrument;
                if (melodicMode == kPadModeRhythm)
                    matrixRefreshActionButtons(); // the taps depend on the instrument
            }
            lightUpPadBoard();
        }

        if (fillState)
        {
            if (popup_type == stepPopupInstr || popup_type == stepPopupOnlyMidiInstr ||
                popup_type == stepPopupOnlySynthAndMidiInstr)
            {
                if (editParam == EditInstr)
                {
                    if (PTE->fillPlace == 2)
                        PTE->fillData[1].from = mtProject.values.lastUsedInstrument;
                    else if (PTE->fillPlace == 3)
                        PTE->fillData[1].to = mtProject.values.lastUsedInstrument;
                }
            }
            functFill();
        }

        showActualParamOnBar(true);
        refreshPattern();
    }
}

void cPatternEditor::setKeyboardExportFunctions()
{
    // funkcje
    ip->clearAllButtons();

    ip->setButtonObj(interfaceButtonLeft, buttonPress, functLeftKeyboard);
    ip->setButtonObj(interfaceButtonRight, buttonPress, functRightKeyboard);
    ip->setButtonObj(interfaceButtonUp, buttonPress, functUpKeyboard);
    ip->setButtonObj(interfaceButtonDown, buttonPress, functDownKeyboard);

    ip->setButtonObj(interfaceButton0, buttonPress, functEnterKeyExport);
    ip->setButtonObj(interfaceButton1, buttonPress, functAutoNameKeyboard);
    ip->setButtonObj(interfaceButton5, buttonPress, functCancelKeyboard);
    ip->setButtonObj(interfaceButton6, buttonPress, functConfirmExportLoad);
    ip->setButtonObj(interfaceButton7, buttonPress, functConfirmExport);

    ip->setButtonObj(interfaceButtonDelete, buttonPress, functDeleteKeyboard);
    ip->setButtonObj(interfaceButtonInsert, buttonPress, functInsertKeyboard);

    ip->setButtonObj(interfaceButtonMiniMiddle, buttonPress, functEnterKeyExport);
}

void cPatternEditor::setKeyboardNamePatternFunctions(void (*confirmFunct)(void),
                                                     bool autoNameEnabled)
{
    // funkcje
    ip->clearAllButtons();
    ip->clearAllPots();

    ip->setButtonObj(interfaceButtonLeft, buttonPress, functLeftKeyboard);
    ip->setButtonObj(interfaceButtonRight, buttonPress, functRightKeyboard);
    ip->setButtonObj(interfaceButtonUp, buttonPress, functUpKeyboard);
    ip->setButtonObj(interfaceButtonDown, buttonPress, functDownKeyboard);

    ip->setButtonObj(interfaceButton0, buttonPress, functEnterKeyExport);

    if (autoNameEnabled)
    {
        ip->setButtonObj(interfaceButton1, buttonPress, functAutoNameKeyboard);
    }

    ip->setButtonObj(interfaceButton6, buttonPress, functCancelKeyboard);
    ip->setButtonObj(interfaceButton7, buttonPress, confirmFunct);

    ip->setButtonObj(interfaceButtonDelete, buttonPress, functDeleteKeyboard);
    ip->setButtonObj(interfaceButtonInsert, buttonPress, functInsertKeyboard);

    ip->setButtonObj(interfaceButtonMiniMiddle, buttonPress, functEnterKeyExport);
}

void cPatternEditor::setOverwriteRenderFunct()
{
    ip->clearButton(interfaceButton6);
    ip->clearButton(interfaceButton7);

    ip->setButtonObj(interfaceButton6, buttonPress, functCancelOverwriteExportFile);
    ip->setButtonObj(interfaceButton7, buttonPress, functOverwriteExportFile);

    ip->blockAllInputsExcept(interfaceButton6, interfaceButton7);
}

// sprawdza czy w danym momencie playhead sekwencji jest na ktoryms ze stepow wyswietlanych na
// ekranie
uint8_t cPatternEditor::refreshPlayheadOnScreen()
{
    if (lastPatternPosition == trackerPattern.patternLength - 1)
        return 1;
    if (lastPatternPosition == trackerPattern.patternLength)
        return 1;

    if (mtConfig.general.patternArrangement == PatternArrangement::kVerticalRevolver) // Revolver
    {
        if ((trackerPattern.playheadPosition > trackerPattern.middleVisibleStep - 6 &&
             trackerPattern.playheadPosition <= trackerPattern.middleVisibleStep + 7) ||
            (trackerPattern.playheadPosition >
             trackerPattern.patternLength - 6 + trackerPattern.middleVisibleStep) ||
            (trackerPattern.playheadPosition <=
             trackerPattern.patternLength + 7 - trackerPattern.middleVisibleStep))
            return 1;
    }
    else if (mtConfig.general.patternArrangement ==
             PatternArrangement::kVerticalOriginal) // Original
    {
        if ((trackerPattern.playheadPosition > trackerPattern.middleVisibleStep - 6 &&
             trackerPattern.playheadPosition <= trackerPattern.middleVisibleStep + 8))
            return 1;
    }
    else
    {
        if ((trackerPattern.playheadPosition > trackerPattern.middleVisibleStep - 6 &&
             trackerPattern.playheadPosition <= trackerPattern.middleVisibleStep + 7))
            return 1;
    }

    return 0;
}

// void cPatternEditor::changeActualTempo(int16_t value)
//{
//	Sequencer::strPattern * pattern = sequencer.getPatternToUI();
//
//	if(pattern->tempo+value < 10) pattern->tempo = 10;
//	else if(pattern->tempo+value > 1000) pattern->tempo = 400;
//	else  pattern->tempo += value;
//
////	showTempo();
//}

void cPatternEditor::changeActualPattern(int16_t value)
{
    // Uwaga: przy value == 0 nie powinny byc wykonywane zadne zmiany na kontrolkach UI
    // bo ta metoda jest wywolywana rowniez z Song Editora podczas wprowadzania zmian.
    sequencer.sequencialSwitch_Reset();
    sequencer.setOnGlobalStep(nullCallback);

    if (value && sequencer.getSeqState() != sequencer.SEQ_STATE_PLAY_PERFORMANCE)
    {
        newFileManager.saveWorkspacePatternNow(mtProject.values.actualPattern);
    }

    mtProject.values.actualPattern =
      clamp<int>(mtProject.values.actualPattern + value, PATTERN_INDEX_MIN, PATTERN_INDEX_MAX);

    newFileManager.loadWorkspacePatternNow(mtProject.values.actualPattern);
    sequencer.switchRamPatternsNow();

    if (value)
    {
        readPatternState();
        refreshPatternParams();
        refreshPattern();

        if (selectedPlace == 0)
        {
            loadPatternsStatus();
            lightUpPadBoard();
        }
    }
}

void cPatternEditor::setActualPattern(int16_t value)
{
    if (sequencer.getSeqState() != sequencer.SEQ_STATE_PLAY_PERFORMANCE)
    {
        newFileManager.saveWorkspacePatternNow(mtProject.values.actualPattern);
    }

    mtProject.values.actualPattern = clamp<int>(value, PATTERN_INDEX_MIN, PATTERN_INDEX_MAX);

    newFileManager.loadWorkspacePatternNow(mtProject.values.actualPattern);
    sequencer.switchRamPatternsNow();

    readPatternState();
    refreshPatternParams();
    refreshPattern();
}
const uint8_t changeLengthVals_elements = 11;
const uint8_t changeLengthVals[changeLengthVals_elements] = { 1,  2,  4,  8,  16, 32,
                                                              48, 64, 80, 96, 128 };
const uint8_t changeStepVals_elements = 7;
const uint8_t changeStepVals[changeLengthVals_elements] = { 0, 1, 2, 4, 8, 16, 32 };
void cPatternEditor::changeActualPatternLength(int16_t value)
{
    Sequencer::strPattern* pattern = sequencer.getPatternToUI();

    if (pattern->track[0].length + value < 0)
        pattern->track[0].length = 0;
    else if (pattern->track[0].length + value > Sequencer::MAXSTEP)
        pattern->track[0].length = Sequencer::MAXSTEP;
    else
        pattern->track[0].length += value;

    for (uint8_t i = 1; i < 8; i++)
        pattern->track[i].length = pattern->track[0].length;

    trackerPattern.patternLength = pattern->track[0].length + 1;

    if (trackerPattern.actualStep > trackerPattern.patternLength - 1)
        trackerPattern.actualStep = trackerPattern.patternLength - 1;

    showLength();

    refreshPattern();

    newFileManager.setActualPatternStructChanged();
}
void cPatternEditor::changeActualPatternLengthByDefinedValues(int16_t dir)
{
    Sequencer::strPattern* pattern = sequencer.getPatternToUI();

    if (dir > 0)
    {
        for (int8_t a = 0; a < changeLengthVals_elements; a++)
        {
            if (pattern->track[0].length < changeLengthVals[a] - 1)
            {
                pattern->track[0].length = changeLengthVals[a] - 1;
                break;
            }
        }
    }
    else if (dir < 0)
    {
        for (int8_t a = changeLengthVals_elements - 1; a >= 0; a--)
        {
            if (pattern->track[0].length > changeLengthVals[a] - 1)
            {
                pattern->track[0].length = changeLengthVals[a] - 1;
                break;
            }
        }
    }

    for (uint8_t i = 1; i < 8; i++)
        pattern->track[i].length = pattern->track[0].length;

    trackerPattern.patternLength = pattern->track[0].length + 1;

    if (trackerPattern.actualStep > trackerPattern.patternLength - 1)
        trackerPattern.actualStep = trackerPattern.patternLength - 1;

    showLength();

    refreshPattern();

    newFileManager.setActualPatternStructChanged();
}

void cPatternEditor::setActualPatternLength(int16_t value)
{
    Sequencer::strPattern* pattern = sequencer.getPatternToUI();

    pattern->track[0].length = clamp<int>(value, 0, Sequencer::MAXSTEP);

    for (uint8_t i = 1; i < 8; i++)
        pattern->track[i].length = pattern->track[0].length;

    trackerPattern.patternLength = pattern->track[0].length + 1;

    if (trackerPattern.actualStep > trackerPattern.patternLength - 1)
        trackerPattern.actualStep = trackerPattern.patternLength - 1;

    showLength();

    refreshPattern();

    newFileManager.setActualPatternStructChanged();
}

void cPatternEditor::changeActualPatternEditStep(int16_t value)
{
    mtProject.values.patternEditStep =
      clamp<int>(mtProject.values.patternEditStep + value, 0, PATTERN_EDIT_STEP_MAX);

    showStep();

    newFileManager.setProjectStructChanged();
}
void cPatternEditor::changeActualPatternEditStepByDefinedValues(int16_t value)
{

    if (value > 0)
    {
        for (int8_t a = 0; a < changeStepVals_elements; a++)
        {
            if (mtProject.values.patternEditStep < changeStepVals[a])
            {
                mtProject.values.patternEditStep = changeStepVals[a];
                break;
            }
        }
    }
    else if (value < 0)
    {
        for (int8_t a = changeStepVals_elements - 1; a >= 0; a--)
        {
            if (mtProject.values.patternEditStep > changeStepVals[a])
            {
                mtProject.values.patternEditStep = changeStepVals[a];
                break;
            }
        }
    }

    showStep();

    newFileManager.setProjectStructChanged();
}

void cPatternEditor::setActualPatternEditStep(int16_t value)
{

    mtProject.values.patternEditStep = clamp<int>(value, 0, PATTERN_EDIT_STEP_MAX);

    showStep();
}

//======================================================================================================================
static void functMuteTrack(uint8_t button, uint8_t state)
{
    if (state == buttonPress)
    {
        bool midiTrack = !isSampleTrack(PTE->trackerPattern.actualTrack);
        int trackIdx = midiTrack ? button + 8 : button;

        if (trackIdx >= getProjectMaxTracks())
        {
            return;
        }

        auto& mute =
          midiTrack ? mtProject.values.midiTrackMute[button] : mtProject.values.trackMute[button];

        mute = !mute;
        if (!midiTrack)
        {
            engine.muteTrack(button, mtProject.values.trackMute[button]);
        }
        PTE->trackerPattern.inactive[trackIdx] = mute;

        display.refreshControl(PTE->patternControl);

        PTE->showMuteButtons(1, midiTrack);

        PTE->setProjectSaveFlags();
    }
}

static void functRecArmTrack(uint8_t button, uint8_t state)
{
    if (state == buttonPress)
    {
        bool midiTrack = !isSampleTrack(PTE->trackerPattern.actualTrack);
        int trackIdx = midiTrack ? button + 8 : button;

        if (trackIdx >= getProjectMaxTracks())
        {
            return;
        }
        sequencer.toogleRecArmedOnTrack(trackIdx);

        display.refreshControl(PTE->patternControl);

        PTE->showRecordArmingButtons(1, midiTrack);
    }
}

void cPatternEditor::refreshEditState()
{
    if (editMode)
    {
        if (trackerPattern.selectState == 0)
        {
            trackerPattern.selectState = 1;
        }

        trackerPattern.selectedParam = editParam;

        focusOnActual();

        focusOnPattern();
    }
    else
    {
        if (trackerPattern.selectState == 0)
        {
            trackerPattern.selectState = 1;
        }

        focusOnActual();

        focusOnPattern();
    }

    if (fillState > 0)
    {
    }
    else if (mtPopups.isNoteKeyboardPopupActive())
    {
    }
    else
    {
        refreshActualActionButtonPage();
    }

    display.refreshControl(patternControl);
}

void cPatternEditor::setPlayheadRangeFromSelection()
{
    trackerPattern.playheadStartTrack = trackerPattern.selectStartTrack;
    trackerPattern.playheadEndTrack = trackerPattern.selectEndTrack;
}

void cPatternEditor::changeFillData(int16_t value, bool rollListOver)
{
    if (fillPlace < 0 && fillPlace > 5)
        return;

    int16_t* ptrVal;
    int16_t min = 0, max;
    uint8_t fillParam = fillPlace;
    uint8_t fillIdx = getFillDataIdx();
    uint8_t fillFx = interfaceGlobals.fxNameToId(fillData[fillIdx].param);

    switch (fillPlace)
    {
        case 1: fillParam = 5; break; // density
        case 2: fillParam = 4; break; // param
        case 3: fillParam = 1; break; // type
        case 4: fillParam = 2; break; // from
        case 5: fillParam = 3; break; // to
    }

    switch (fillParam)
    {
        case 0: // step
            ptrVal = &fillData[fillIdx].fillStep;
            min = Sequencer::fillStepNote;
            max = Sequencer::fillStepEnd__ - 1;
            break;
        case 1: // type
            ptrVal = &fillData[fillIdx].type;
            max = fillTypeList.length - 1;
            break;
        case 2: // from
            if (editParam == EditInstr)
            {
                value = clamp<int>(value, -5, 5);
            }
            ptrVal = &fillData[fillIdx].from;
            if (isMicVolView && editParam >= EditFx1)
            {
                min = 0;
                max = 100;
            }
            else
            {
                min = (editParam < EditFx1
                         ? 0
                         : sequencer.getFxMin(fillFx));
                max = (editParam == EditNote
                         ? 127
                         : (editParam == EditInstr
                              ? kTotalInstrumentsCount - 1
                              : sequencer.getFxMax(fillFx)));
            }
            break;
        case 3: // to
            if (fillData[fillIdx].type == 0)
            {
                return;
            }
            if (editParam == EditInstr)
            {
                value = clamp<int>(value, -5, 5);
            }
            ptrVal = &fillData[fillIdx].to;
            if (isMicVolView && editParam >= EditFx1)
            {
                min = 0;
                max = 100;
            }
            else
            {
                min = (editParam < EditFx1
                         ? 0
                         : sequencer.getFxMin(fillFx));
                max = (editParam == EditNote
                         ? 127
                         : (editParam == EditInstr
                              ? kTotalInstrumentsCount - 1
                              : sequencer.getFxMax(fillFx)));
            }
            break;
        case 4: // param
            if (isMicVolView && editParam >= EditFx1)
            {
                return;
            }
            value = clamp<int>(value, -5, 5);
            ptrVal = &fillData[fillIdx].param;
            min = (editParam == EditNote ? 0 : -1);
            max = (editParam == EditNote ? MAX_SCALE : FX_COUNT - 1 - FX_COUNT_HIDDEN_FXes);
            break;
        case 5: // density
            ptrVal = &fillData[fillIdx].density[fillData[fillIdx].fillStep];
            min = 1;
            max = Sequencer::MAX_FILL_DENSITY;
            break;

        default: return;
    }

    if (*ptrVal + value < min)
        *ptrVal = min;
    else if (*ptrVal + value > max)
        *ptrVal = (rollListOver ? min : max);
    else
        *ptrVal += value;

    switch (fillParam)
    {
        case 0: refreshFillStep(); break;
        case 1: refreshFillType(); break;
        case 2: refreshFillFrom(); break;
        case 3: refreshFillTo(); break;
        case 4: refreshFillParam(); break;
        case 5: refreshFillDensity(); break;
        default: return;
    }
}

void cPatternEditor::changneFillDataByPad(uint8_t pad)
{
    uint8_t fillParam = fillPlace;
    uint8_t fillIdx = getFillDataIdx();

    switch (fillPlace)
    {
        case 1: fillParam = 5; break; // density
        case 2: fillParam = 4; break; // param
        case 3: fillParam = 1; break; // type
        case 4: fillParam = 2; break; // from
        case 5: fillParam = 3; break; // to
    }

    switch (fillParam)
    {
        case 0: // step
        {
            if (pad < Sequencer::fillStepEnd__)
                fillData[fillIdx].fillStep = pad;
            break;
        }
        case 1: // type
        {
            if (pad < 3)
                fillData[fillIdx].type = pad;
            break;
        }
        case 2: // from
        {
            if (editParam == EditNote)
            {
                bool isBeatSlice =
                  mtProject.values.lastUsedInstrument < kSampleInstrumentsCount &&
                  mtProject.instrument[mtProject.values.lastUsedInstrument].playMode ==
                    playModeBeatSlice;

                fillData[fillIdx].from = mtPadBoard.getNoteFromPad(pad, isBeatSlice);
            }
            else if (editParam == EditInstr)
                fillData[fillIdx].from = pad;
            else if (isMicVolView)
                fillData[fillIdx].from = roundf(mapClamped<float>(pad, 0, 47, 0, 100));
            else
            {
                int16_t min_fx =
                  sequencer.getFxMin(interfaceGlobals.fxNameToId(fillData[fillIdx].param));
                int16_t max_fx =
                  sequencer.getFxMax(interfaceGlobals.fxNameToId(fillData[fillIdx].param));

                fillData[fillIdx].from = mapClamped<int>(pad, 0, 47, min_fx, max_fx);

                if (fillData[fillIdx].from < min_fx)
                    fillData[fillIdx].from = min_fx;
                if (fillData[fillIdx].from > max_fx)
                    fillData[fillIdx].from = max_fx;
            }
            break;
        }
        case 3: // to
        {
            if (editParam == EditNote)
            {
                bool isBeatSlice =
                  mtProject.values.lastUsedInstrument < kSampleInstrumentsCount &&
                  mtProject.instrument[mtProject.values.lastUsedInstrument].playMode ==
                    playModeBeatSlice;

                fillData[fillIdx].to = mtPadBoard.getNoteFromPad(pad, isBeatSlice);
            }
            else if (editParam == EditInstr)
                fillData[fillIdx].to = pad;
            else if (isMicVolView)
                fillData[fillIdx].to = roundf(mapClamped<float>(pad, 0, 47, 0, 100));
            else
            {
                int16_t min_fx =
                  sequencer.getFxMin(interfaceGlobals.fxNameToId(fillData[fillIdx].param));
                int16_t max_fx =
                  sequencer.getFxMax(interfaceGlobals.fxNameToId(fillData[fillIdx].param));

                fillData[fillIdx].to = mapClamped<int>(pad, 0, 47, min_fx, max_fx);

                if (fillData[fillIdx].to < min_fx)
                    fillData[fillIdx].to = min_fx;
                if (fillData[fillIdx].to > max_fx)
                    fillData[fillIdx].to = max_fx;
            }
            break;
        }
        case 4: // param
        {
            if (editParam == EditNote)
            {
                if (pad < MAX_SCALE)
                    fillData[fillIdx].param = pad;
            }
            else if (editParam >= 2 && !isMicVolView)
            {
                if (pad < FX_COUNT - FX_COUNT_HIDDEN_FXes)
                    fillData[fillIdx].param = pad;
            }
            break;
        }
        default: break;
    }

    switch (fillParam)
    {
        case 0: refreshFillStep(); break;
        case 1: refreshFillType(); break;
        case 2: refreshFillFrom(); break;
        case 3: refreshFillTo(); break;
        case 4: refreshFillParam(); break;
        case 5: refreshFillDensity(); break;
        default: return;
    }
}

void cPatternEditor::changeFillDataByActionButton(uint8_t place)
{
    if (place > 5)
        return;

    if (place == fillPlace && (place < 4 || editParam == EditInstr || editParam == EditNote))
    {
        changeFillData(1, true);
    }
}

bool cPatternEditor::isFillPlaceValid(uint8_t place)
{
    uint8_t fillIdx = getFillDataIdx();
    // place 2 not available in instrument mode or mic/vol mode
    // place 1 not available in some step modes
    return !(((editParam == EditInstr || (isMicVolView && editParam >= EditFx1)) && place == 2) ||
             (fillData[fillIdx].fillStep < Sequencer::fillStepRandom && place == 1) ||
             (fillData[fillIdx].type == 0 && place > 4));
}

void cPatternEditor::setFillPlace(uint8_t place, int8_t dir)
{
    if (place < 0 || place > 5)
        return;

    if (dir == 0)
    {
        if (isFillPlaceValid(place))
        {
            fillPlace = place;
        }
        return;
    }
    else if (dir > 0)
    {
        if ((place > 5))
            fillPlace = place - dir;
        else
            fillPlace = place;
    }
    else if (dir < 0)
    {
        fillPlace = place;
    }
}

void cPatternEditor::changeFillPlace(int8_t diff)
{
    while (!isFillPlaceValid(fillPlace + diff) && fillPlace + diff >= 0 && fillPlace + diff <= 5)
    {
        diff += (diff >= 0 ? 1 : -1);
    }

    setFillPlace(fillPlace + diff, diff);
}

void cPatternEditor::refreshFillPlace()
{
}

void cPatternEditor::setMuteFunct(uint8_t state)
{
    if (state == 0)
    {
    }
    else
    {
        ip->setButtonObj(interfaceButton0, functMuteTrack);
        ip->setButtonObj(interfaceButton1, functMuteTrack);
        ip->setButtonObj(interfaceButton2, functMuteTrack);
        ip->setButtonObj(interfaceButton3, functMuteTrack);
        ip->setButtonObj(interfaceButton4, functMuteTrack);
        ip->setButtonObj(interfaceButton5, functMuteTrack);
        ip->setButtonObj(interfaceButton6, functMuteTrack);
        ip->setButtonObj(interfaceButton7, functMuteTrack);
    }
}
void cPatternEditor::setRecArmingFunct(uint8_t state)
{
    if (state == 0)
    {
    }
    else
    {
        ip->setButtonObj(interfaceButton0, functRecArmTrack);
        ip->setButtonObj(interfaceButton1, functRecArmTrack);
        ip->setButtonObj(interfaceButton2, functRecArmTrack);
        ip->setButtonObj(interfaceButton3, functRecArmTrack);
        ip->setButtonObj(interfaceButton4, functRecArmTrack);
        ip->setButtonObj(interfaceButton5, functRecArmTrack);
        ip->setButtonObj(interfaceButton6, functRecArmTrack);
        ip->setButtonObj(interfaceButton7, functRecArmTrack);
    }
}

uint8_t cPatternEditor::isCursorInSelection()
{
    uint8_t x1 = 0, x2 = 0;
    uint16_t y1 = 0, y2 = 0;

    if (trackerPattern.selectEndStep > trackerPattern.selectStartStep)
    {
        y1 = trackerPattern.selectStartStep;
        y2 = trackerPattern.selectEndStep;
    }
    else
    {
        y2 = trackerPattern.selectStartStep;
        y1 = trackerPattern.selectEndStep;
    }

    if (trackerPattern.selectEndTrack > trackerPattern.selectStartTrack)
    {
        x1 = trackerPattern.selectStartTrack;
        x2 = trackerPattern.selectEndTrack;
    }
    else
    {
        x2 = trackerPattern.selectStartTrack;
        x1 = trackerPattern.selectEndTrack;
    }

    if (trackerPattern.actualStep < y1 || trackerPattern.actualStep > y2 ||
        trackerPattern.actualTrack < x1 || trackerPattern.actualTrack > x2)
        return 0;

    return 1;
}

bool cPatternEditor::isSelectionOrCursorInMidiTracks()
{
    if (trackerPattern.selectState == 2)
    {
        if (trackerPattern.selectStartTrack >= kSampleTracks ||
            trackerPattern.selectEndTrack >= kSampleTracks ||
            trackerPattern.actualTrack >= kSampleTracks)
        {
            return true;
        }
    }
    else
    {
        if (trackerPattern.actualTrack >= kSampleTracks)
        {
            return true;
        }
    }

    return false;
}

void cPatternEditor::setProjectSaveFlags()
{
    newFileManager.setProjectStructChanged();
}

void cPatternEditor::startExportSelection()
{
    if (PTE->saveClockConfig == 255)
    {
        PTE->saveClockConfig = mtConfig.midi.clkIn;
        mtConfig.midi.clkIn = 0;
    }

    keyboardManager.deactivateKeyboard();

    if (newFileManager.exportSoundRenderSelection(PTE->keyboardManager.getName()))
    {
        // PE->ip->setButtonObj(interfaceButton7, buttonPress, functExportCancel);
        // PE->ip->blockAllInputsExcept(interfaceButton7);
        PTE->ip->blockAllInputs();
    }
}

void cPatternEditor::endExportSelection()
{
    if (saveClockConfig > 0 && saveClockConfig < 3)
    {
        mtConfig.midi.clkIn = saveClockConfig;
    }

    if (isLoadAfterSave)
    {
        isLoadAfterSave = false;

        // check if its enough memory
        if ((mtProject.used_memory + exporter.getRenderLength() * 2) > mtProject.max_memory)
        {
            showFullMemoryInBank();
        }
        else
        {
            // check if there is free instrument slot
            PTE->firstFreeInstrumentSlotFound = -1;
            for (uint8_t i = 0; i < kSampleInstrumentsCount; i++)
            {
                if (!mtProject.instrument[i].isActive)
                {
                    PTE->firstFreeInstrumentSlotFound = i;
                    break;
                }
            }

            if (PTE->firstFreeInstrumentSlotFound == -1)
            {
                showFullInstrumentInBank();
            }
            else
            {
                // now import
                char localPatch[255];
                sprintf(localPatch, "Export/%s/Selection", newFileManager.getCurrentProjectName());
                if (newFileManager.importSampleToProject(localPatch,
                                                         PTE->keyboardManager.getName(),
                                                         PTE->firstFreeInstrumentSlotFound))
                {
                    return;
                }
            }
        }
    }

    // if not import or error just end here
    ip->unblockAllInputs();
    start(0);
}

//==============================================================================================================
//==============================================================================================================

void functEncoder(int16_t value)
{
    if (PTE->keyboardManager.getState())
    {
#ifdef TRACKER_MINI
        PTE->keyboardManager.confirmKey();
#endif
        return;
    }

    if (PTE->fillState > 0)
    {
        bool invertValForList = false;
        if (interfaceGlobals.invertValForList) // tracker mini
        {
            invertValForList =
              (PTE->fillPlace == 0 || PTE->fillPlace == 2 || PTE->fillPlace == 3) ||
              (PTE->editParam == cPatternEditor::EditInstr &&
               (PTE->fillPlace == 4 || PTE->fillPlace == 5));

            if (PTE->editParam == PTE->EditNote)
            {
                value = value == 10 ? 12 : (value == -10 ? -12 : value);
            }
        }

        PTE->changeFillData(invertValForList ? -value : value);
        return;
    }

    if (PTE->padModeListOpen && PTE->selectedPlace < 0)
    {
        // one notch = one line: Shift, often still held here, multiplies the encoder value
        if (value != 0)
            PTE->padModeListMove(value > 0 ? 1 : -1);
        return;
    }

    if (PTE->matrixKitHeldKey() >= 0 && PTE->selectedPlace < 0)
    {
        if (value != 0)
            PTE->matrixKitJog(value > 0 ? 1 : -1);
        return;
    }

    // MATRIX PROTOTYPE: encoder edits the note of the held step pads
    if (PTE->matrixMode && PTE->matrixHeldMask != 0 && PTE->selectedPlace < 0 &&
        mtPopups.getStepPopupState() == stepPopupNone && PTE->fillState == 0)
    {
        PTE->matrixEncoder(value);
        return;
    }

    if (PTE->melodicMode != 0 && PTE->selectedPlace < 0 &&
        !PTE->buttons->isButtonPressed(interfaceButtonPattern) &&
        mtPopups.getStepPopupState() == stepPopupNone)
    {
        PTE->melodicEncoder(value);
        return;
    }

    if (PTE->selectedPlace >= 0)
    {

        switch (PTE->selectedPlace)
        {
            case 0: PTE->changeActualPattern(value); break;
            case 1: PTE->changeActualPatternLength(value); break;
            case 2: PTE->changeActualPatternEditStep(value); break;
            case 5:
            case 6: functUndoRedoOnLeftRight(value); break;
        }

        PTE->lightUpPadBoard();

        return;
    }

    if (PTE->buttons->isButtonPressed(interfaceButtonPattern))
    {
        PTE->changeActualPattern(value);
        return;
    }

    if (PTE->editMode == 0)
    {
        value = interfaceGlobals.invertValForList ? -value : value;

        if (!sequencer.isStop())
        {
            return;
        }
        // przesuwanie lewo-prawo
        // if(PTE->trackerPattern.actualTrack + value < 0) PTE->trackerPattern.actualTrack = 0;
        // else if(PTE->trackerPattern.actualTrack + value > 7) PTE->trackerPattern.actualTrack = 7;
        // else  PTE->trackerPattern.actualTrack += value;

        if (PTE->isSelectingNow == 1) // konczenie zaznaczania
        {
            PTE->isSelectingNow = 0;
            PTE->trackerPattern.selectColumn = 0;
            PTE->trackerPattern.selectState = 1;
        }

        value = clamp<int>(value, -10, 10);

        // przesuwanie gora-dol
        if (PTE->trackerPattern.actualStep + value < 0)
            PTE->trackerPattern.actualStep = 0;
        else if (PTE->trackerPattern.actualStep + value > PTE->trackerPattern.patternLength - 1)
            PTE->trackerPattern.actualStep = PTE->trackerPattern.patternLength - 1;
        else
            PTE->trackerPattern.actualStep += value;

        PTE->focusOnActual();
        PTE->showFxInfo();
        PTE->refreshPattern();
        PTE->lightUpPadBoard();

        return;
    }

    // czy parametr widoczny jesli np. pokazywane tylko 2 parametry 8 trackow
    if (PTE->patternViewMode > 0 && !(PTE->patternViewMode & (1 << PTE->editParam)))
    {
        return;
    }

    sendSelection();
    changeSelectedStepValue(value);

    PTE->showActualParamOnBar();

    PTE->lightUpPadBoard();
    PTE->refreshPattern();
}

static void functShift(uint8_t state)
{
    if (PTE->fillState)
    {
        return;
    }

    if (state == buttonPress)
    {
        if (mtPopups.getStepPopupState() !=
            stepPopupNone) // ukrywa popup nuta...fx jesli jest wyswietlany
        {
            PTE->insertOnPopupHideDisabled =
              1; // dezaktywuje wstawianie danych na wyjecie z popupow
            PTE->cancelPopups();
            PTE->insertOnPopupHideDisabled = 0; // a tu aktywuje spowrotem
        }
        else if (mtPopups.isNoteKeyboardPopupActive())
        {
            mtPopups.toggleNoteKeyboardPopup(InterfacePopups::noteKeyboardOption::kShowEditButtons);
        }
        else
        {
            if (PTE->selectedPlace < 0)
            {
                PTE->showMuteButtons(1, !isSampleTrack(PTE->trackerPattern.actualTrack));
                PTE->setMuteFunct(1);
            }
        }
    }
    else if (state == buttonRelease)
    {
        //		if(PTE->isSelectingNow == 1) // konczenie zaznaczania po puszczeniu shifta
        //		{
        //			PTE->isSelectingNow = 0;
        //			PTE->trackerPattern.selectColumn = 0;
        //			PTE->trackerPattern.selectState = 1;
        //		}

        // PTE->showMuteButtons(0);
        PTE->refreshEditState(); // <<== zawiera PTE->refreshActualActionButtonPage();

        if (mtPopups.isNoteKeyboardPopupActive())
        {
            mtPopups.toggleNoteKeyboardPopup(InterfacePopups::noteKeyboardOption::kForceShow);
        }
    }
}

static void functLeft()
{
    if (PTE->padModeArrow(moveLeft))
        return;

    if (PTE->fillState > 0)
    {
        PTE->changeFillPlace(-1);
        PTE->activateFillPopupBorder();
        return;
    }

    if (PTE->selectedPlace >= 0 && PTE->selectedPlace < 8)
    {
        switch (PTE->selectedPlace)
        {
            case 0:
            {
                if (sequencer.isPlay())
                {
                    sequencer.sequencialSwitch_changeNextPattern(-1);
                }
                else
                {
                    PTE->changeActualPattern(-1);
                }
                return;
            }
            case 1: PTE->changeActualPatternLengthByDefinedValues(-1); return;
            case 2: PTE->changeActualPatternEditStepByDefinedValues(-1); return;
            case 5:
            case 6: functUndoRedoOnLeftRight(-1); return;
            default: break;
        }
        return;
    }

    if (PTE->buttons->isButtonPressed(interfaceButtonPattern))
    {
        if (sequencer.isPlay())
        {
            sequencer.sequencialSwitch_changeNextPattern(-1);
        }
        else
        {
            PTE->changeActualPattern(-1);
        }
        return;
    }

    PTE->changeActualStep(moveLeft);
}

static void functRight()
{
    if (PTE->padModeArrow(moveRight))
        return;

    if (PTE->fillState > 0)
    {
        PTE->changeFillPlace(1);
        PTE->activateFillPopupBorder();
        return;
    }

    if (PTE->selectedPlace >= 0 && PTE->selectedPlace < 8)
    {
        switch (PTE->selectedPlace)
        {
            case 0:
            {
                if (sequencer.isPlay())
                {
                    sequencer.sequencialSwitch_changeNextPattern(1);
                }
                else
                {
                    PTE->changeActualPattern(1);
                }
                return;
            }
            case 1: PTE->changeActualPatternLengthByDefinedValues(1); return;
            case 2: PTE->changeActualPatternEditStepByDefinedValues(1); return;
            case 5:
            case 6: functUndoRedoOnLeftRight(1); return;
            default: break;
        }
        return;
    }

    if (PTE->buttons->isButtonPressed(interfaceButtonPattern))
    {
        if (sequencer.isPlay())
        {
            sequencer.sequencialSwitch_changeNextPattern(1);
        }
        else
        {
            PTE->changeActualPattern(1);
        }
        return;
    }

    PTE->changeActualStep(moveRight);
}

static void functUp()
{
    if (PTE->padModeArrow(moveUp))
        return;

    if (PTE->fillState > 0)
    {
        bool isList = (PTE->fillPlace == 0 || PTE->fillPlace == 2 || PTE->fillPlace == 3) ||
                      (PTE->editParam == cPatternEditor::EditInstr &&
                       (PTE->fillPlace == 4 || PTE->fillPlace == 5));
        PTE->changeFillData(isList ? -1 : 1);
        return;
    }

    if (PTE->selectedPlace >= 0 && PTE->selectedPlace < 8)
    {
        switch (PTE->selectedPlace)
        {
            // case 0: PTE->changeActualTempo(1); 			 return 1;
            case 0: PTE->changeActualPattern(1); return;
            case 1: PTE->changeActualPatternLength(1); return;
            case 2: PTE->changeActualPatternEditStep(1); return;
            default: break;
        }
        return;
    }

    if (PTE->buttons->isButtonPressed(interfaceButtonPattern))
    {
        PTE->changeActualPattern(1);
        return;
    }

    PTE->changeActualStep(moveUp);
}

static void functDown()
{
    if (PTE->padModeArrow(moveDown))
        return;

    if (PTE->fillState > 0)
    {
        bool isList = (PTE->fillPlace == 0 || PTE->fillPlace == 2 || PTE->fillPlace == 3) ||
                      (PTE->editParam == cPatternEditor::EditInstr &&
                       (PTE->fillPlace == 4 || PTE->fillPlace == 5));
        PTE->changeFillData(isList ? 1 : -1);
        return;
    }

    if (PTE->selectedPlace >= 0 && PTE->selectedPlace < 8)
    {
        switch (PTE->selectedPlace)
        {
            // case 0: PTE->changeActualTempo(-1); 			return 1;
            case 0: PTE->changeActualPattern(-1); return;
            case 1: PTE->changeActualPatternLength(-1); return;
            case 2: PTE->changeActualPatternEditStep(-1); return;
            default: break;
        }

        return;
    }

    if (PTE->buttons->isButtonPressed(interfaceButtonPattern))
    {
        PTE->changeActualPattern(-1);
        return;
    }

    PTE->changeActualStep(moveDown);
}

//=========================================================================================================
//=========================================================================================================
//=========================================================================================================

void cPatternEditor::changeActualStep(uint8_t direction)
{
    if (mtConfig.general.patternArrangement >= kPatternArrangementCount)
    {
        return;
    }
    if (direction >= 4)
    {
        return;
    }

    switch (arrangementDirection[mtConfig.general.patternArrangement][direction])
    {
        case moveUp: previousStep(); break;
        case moveDown: nextStep(); break;
        case moveRight: nextTrack(); break;
        case moveLeft: previousTrack(); break;
        default: break;
    }
}

void cPatternEditor::previousTrack()
{
    uint8_t shiftPressed = buttons->isButtonPressed(interfaceButtonShift);

    if (PTE->editMode || sequencer.isStop())
    {
        if (shiftPressed &&
            PTE->isSelectingNow == 0) // pierwsze wcisniecie kierunku po wcisnieciu shift
        {
            PTE->trackerPattern.selectStartStep = PTE->trackerPattern.actualStep;
            PTE->trackerPattern.selectStartTrack = PTE->trackerPattern.actualTrack;
            // PTE->trackerPattern.selectState = 1;
            PTE->isSelectingNow = 1;
        }

        bool cursorAtEdge = true;
        if (PTE->trackerPattern.actualTrack > 0)
        {
            PTE->trackerPattern.actualTrack--;
            cursorAtEdge = false;
        }

        PTE->focusOnActual();

        if (shiftPressed && PTE->trackerPattern.selectColumn == 1) // zaznaczanie kolumny
        {
            PTE->trackerPattern.selectEndStep = PTE->trackerPattern.patternLength - 1;
            PTE->trackerPattern.selectEndTrack = PTE->trackerPattern.actualTrack;
            if (cursorAtEdge)
            {
                PTE->trackerPattern.selectStartTrack = getProjectMaxTracks() - 1;
            }
            PTE->trackerPattern.selectState = 2;
            PTE->isSelectingNow = 1;
        }
        else if (shiftPressed && PTE->trackerPattern.selectColumn == 0)
        {
            PTE->trackerPattern.selectEndStep = PTE->trackerPattern.actualStep;
            PTE->trackerPattern.selectEndTrack = PTE->trackerPattern.actualTrack;
            if (cursorAtEdge)
            {
                PTE->trackerPattern.selectStartTrack = getProjectMaxTracks() - 1;
            }
            PTE->trackerPattern.selectState = 2;
        }
        else if (!shiftPressed)
        {
            PTE->trackerPattern.selectState = 1;
            PTE->trackerPattern.selectColumn = 0;
            PTE->isSelectingNow = 0;
            // display.refreshControl(PTE->patternControl);
        }
    }
    else
    {
        // if(PTE->patternViewMode == 0 && PTE->trackerPattern.firstVisibleTrack > 0 )
        // PTE->trackerPattern.firstVisibleTrack--;

        if (PTE->trackerPattern.actualTrack > 0)
            PTE->trackerPattern.actualTrack--;
        PTE->focusOnActual();
    }

    PTE->showFxInfo();

    PTE->lightUpPadBoard();
    display.refreshControl(PTE->patternControl);
}

void cPatternEditor::nextTrack()
{

    uint8_t shiftPressed = buttons->isButtonPressed(interfaceButtonShift);

    if (PTE->editMode || sequencer.isStop())
    {
        if (shiftPressed &&
            PTE->isSelectingNow == 0) // pierwsze wcisniecie kierunku po wcisnieciu shift
        {
            PTE->trackerPattern.selectStartStep = PTE->trackerPattern.actualStep;
            PTE->trackerPattern.selectStartTrack = PTE->trackerPattern.actualTrack;
            // PTE->trackerPattern.selectState = 1;
            PTE->isSelectingNow = 1;
        }

        bool cursorAtEdge = true;
        if (PTE->trackerPattern.actualTrack < getProjectMaxTracks() - 1)
        {
            PTE->trackerPattern.actualTrack++;
            cursorAtEdge = false;
        }

        PTE->focusOnActual();

        if (shiftPressed && PTE->trackerPattern.selectColumn == 1) // zaznaczanie kolumny
        {
            PTE->trackerPattern.selectEndStep = PTE->trackerPattern.patternLength - 1;
            PTE->trackerPattern.selectEndTrack = PTE->trackerPattern.actualTrack;
            if (cursorAtEdge)
            {
                PTE->trackerPattern.selectStartTrack = getProjectMaxTracks() - 1;
            }
            PTE->trackerPattern.selectState = 2;
            PTE->isSelectingNow = 1;
        }
        else if (shiftPressed && PTE->trackerPattern.selectColumn == 0)
        {
            PTE->trackerPattern.selectEndStep = PTE->trackerPattern.actualStep;
            PTE->trackerPattern.selectEndTrack = PTE->trackerPattern.actualTrack;
            if (cursorAtEdge)
            {
                PTE->trackerPattern.selectStartTrack = getProjectMaxTracks() - 1;
            }
            PTE->trackerPattern.selectState = 2;
        }
        else if (!shiftPressed)
        {
            PTE->trackerPattern.selectState = 1;
            PTE->trackerPattern.selectColumn = 0;
            PTE->isSelectingNow = 0;
            // display.refreshControl(PTE->patternControl);
        }
    }
    else
    {
        // if(PTE->patternViewMode == 0 && PTE->trackerPattern.firstVisibleTrack < 4 )
        // PTE->trackerPattern.firstVisibleTrack++;

        if (PTE->trackerPattern.actualTrack < getProjectMaxTracks() - 1)
            PTE->trackerPattern.actualTrack++;
        PTE->focusOnActual();
    }

    PTE->showFxInfo();

    PTE->lightUpPadBoard();
    display.refreshControl(PTE->patternControl);
}

void cPatternEditor::previousStep()
{
    uint8_t shiftPressed = buttons->isButtonPressed(interfaceButtonShift);

    if (PTE->editMode == 0 && melodicMode == 0)
    {
        if (!sequencer.isStop())
        {
            return;
        }
    }

    if (/*PTE->editMode == 1 &&*/ shiftPressed &&
        PTE->trackerPattern.actualStep == 0) // zaznaczanie calej kolumny
    {
        if (PTE->trackerPattern.selectColumn == 1) // zaznacz wszystko
        {
            PTE->trackerPattern.selectStartStep = 0;
            PTE->trackerPattern.selectStartTrack = 0;
            PTE->trackerPattern.selectEndStep = PTE->trackerPattern.patternLength - 1;
            PTE->trackerPattern.selectEndTrack = getProjectMaxTracks() - 1;
            PTE->trackerPattern.selectState = 2;
            PTE->isSelectingNow = 1;
        }
        else // zaznacz kolumne
        {
            PTE->trackerPattern.selectColumn = 1;

            PTE->trackerPattern.selectStartStep = 0;
            PTE->trackerPattern.selectStartTrack = PTE->trackerPattern.actualTrack;
            PTE->trackerPattern.selectEndStep = PTE->trackerPattern.patternLength - 1;
            PTE->trackerPattern.selectEndTrack = PTE->trackerPattern.actualTrack;
            PTE->trackerPattern.selectState = 2;
            PTE->isSelectingNow = 1;
        }
    }

    if (/*PTE->editMode == 1 &&*/ shiftPressed && PTE->isSelectingNow == 0) // poczatek zaznaczenia
    {
        PTE->trackerPattern.selectStartStep = PTE->trackerPattern.actualStep;
        PTE->trackerPattern.selectStartTrack = PTE->trackerPattern.actualTrack;
        // PTE->trackerPattern.selectState = 1;
        PTE->isSelectingNow = 1;
    }

    if (PTE->trackerPattern.actualStep > 0)
        PTE->trackerPattern.actualStep--; // zmiana pozycji kursora
    else if (!shiftPressed)
        PTE->trackerPattern.actualStep = PTE->trackerPattern.patternLength - 1;

    if (/*PTE->editMode == 1 &&*/ shiftPressed &&
        PTE->trackerPattern.selectColumn == 0) // kontynuacja zaznaczania
    {
        PTE->trackerPattern.selectEndStep = PTE->trackerPattern.actualStep;
        PTE->trackerPattern.selectEndTrack = PTE->trackerPattern.actualTrack;
        PTE->trackerPattern.selectState = 2;
    }
    else if (!shiftPressed)
    {
        PTE->trackerPattern.selectColumn = 0;
        PTE->trackerPattern.selectState = 1;
        PTE->isSelectingNow = 0;
        // display.refreshControl(PTE->patternControl);
    }

    PTE->showFxInfo();

    PTE->refreshPattern();
    PTE->lightUpPadBoard();
}

void cPatternEditor::nextStep()
{
    uint8_t shiftPressed = buttons->isButtonPressed(interfaceButtonShift);

    if (PTE->editMode == 0 && melodicMode == 0)
    {
        if (!sequencer.isStop())
        {
            return;
        }
    }

    if (/*PTE->editMode == 1 &&*/ shiftPressed && PTE->isSelectingNow == 0)
    {
        PTE->trackerPattern.selectStartStep = PTE->trackerPattern.actualStep;
        PTE->trackerPattern.selectStartTrack = PTE->trackerPattern.actualTrack;
        // PTE->trackerPattern.selectState = 1;
        PTE->isSelectingNow = 1;
    }

    if (PTE->trackerPattern.actualStep < PTE->trackerPattern.patternLength - 1)
        PTE->trackerPattern.actualStep++;
    else if (!shiftPressed)
        PTE->trackerPattern.actualStep = 0;

    if (/*PTE->editMode == 1 &&*/ shiftPressed)
    {
        PTE->trackerPattern.selectEndStep = PTE->trackerPattern.actualStep;
        PTE->trackerPattern.selectEndTrack = PTE->trackerPattern.actualTrack;
        PTE->trackerPattern.selectState = 2;
        PTE->trackerPattern.selectColumn = 0;
    }
    else
    {
        PTE->trackerPattern.selectState = 1;
        PTE->trackerPattern.selectColumn = 0;
        PTE->isSelectingNow = 0;
        // display.refreshControl(PTE->patternControl);
    }

    PTE->showFxInfo();

    PTE->refreshPattern();
    PTE->lightUpPadBoard();
}

//-----------------------------------------------------------------------------------
//-----------------------------------------------------------------------------------
//-----------------------------------------------------------------------------------
static void functNote(uint8_t state)
{
    if (state == buttonPress)
    {
        PTE->toggledMicVolOnPress = false;
        if (PTE->editParam == cPatternEditor::EditNote && PTE->fillState == 0 &&
            PTE->patternViewMode == 0 && !PTE->buttons->isButtonPressed(interfaceButtonPattern) &&
            !PTE->buttons->isButtonPressed(interfaceButtonShift) &&
            !PTE->buttons->isButtonPressed(interfaceButtonDelete) &&
            !PTE->buttons->isButtonPressed(interfaceButtonCopy) &&
            !mtPopups.isNoteKeyboardPopupActive())
        {
            PTE->isMicVolView = !PTE->isMicVolView;
            PTE->toggledMicVolOnPress = true;
        }

        PTE->lightUpPadBoard();
        PTE->setStepButtonState(0, 1);
        PTE->wasNotesEditBefore = 0;
        PTE->previousEditParam = PTE->editParam;
        PTE->editParam = cPatternEditor::EditNote;
        PTE->trackerPattern.selectedParam = 0;
        if (PTE->toggledMicVolOnPress)
        {
            PTE->refreshPattern();
        }
        else
        {
            display.refreshControl(PTE->patternControl);
        }

        PTE->showActualParamOnBar();
        PTE->cancelPopups();

        if (PTE->buttons->isButtonPressed(interfaceButtonPattern)) // zmiana widoku na 8 trackow
        {
            PTE->setPatternViewMode(1);
        }
        else
        {
            PTE->changePatternViewMode(1);
        }

#ifdef TRACKER_MINI
        if (PTE->buttons->isButtonPressed(interfaceButtonShift) && PTE->fillState == 0)
        {
            bool popupShown = mtPopups.toggleNoteKeyboardPopup();
            if (!popupShown)
            {
                PTE->setDefaultScreenFunct();
                PTE->refreshEditState();
            }
        }
        else if (mtPopups.isNoteKeyboardPopupActive())
        {
            PTE->showNotePopup();
        }
#endif

        if (PTE->fillState > 0)
        {
            PTE->showFillPopup();
            PTE->trackerPattern.popupMode |= 1;
            PTE->lightUpPadBoard();
            return;
        }

        PTE->focusOnPattern();
    }
    else if (state == buttonHold)
    {
    }
    else if (state == buttonRelease)
    {
        PTE->toggledMicVolOnPress = false;
        PTE->setStepButtonState(0, 0);
        PTE->cancelPopups();
        PTE->dontShowPopupsUntilButtonRelease = 0;
    }
}

//-----------------------------------------------------------------------------------
static void functInstrument(uint8_t state)
{
    if (mtPopups.isNoteKeyboardPopupActive())
    {
        mtPopups.toggleNoteKeyboardPopup();
        PTE->setDefaultScreenFunct();
        PTE->refreshEditState();
    }

    if (state == buttonPress)
    {
        PTE->setStepButtonState(1, 1);
        if (PTE->editParam == cPatternEditor::EditNote)
        {
            PTE->wasNotesEditBefore = 1;
        }
        PTE->previousEditParam = PTE->editParam;
        PTE->editParam = cPatternEditor::EditInstr;
        PTE->trackerPattern.selectedParam = 1;
        display.refreshControl(PTE->patternControl);

        PTE->showActualParamOnBar();
        PTE->cancelPopups();

        if (PTE->buttons->isButtonPressed(interfaceButtonPattern)) // zmiana widoku na 8 trackow
        {
            PTE->setPatternViewMode(2);
        }
        else
        {
            PTE->changePatternViewMode(2);
        }

        if (PTE->fillState > 0)
        {
            //			PTE->wasNotesEditBefore = 0;
            PTE->showFillPopup();
            PTE->trackerPattern.popupMode |= 1;
            PTE->lightUpPadBoard();
            return;
        }

        sequencer.stopManualNotes();

        PTE->focusOnPattern();
    }
    else if (state == buttonHold)
    {
    }
    else if (state == buttonRelease)
    {
        PTE->setStepButtonState(1, 0);

        // powrot do nuty po wybraniu instrumentu
        if (PTE->fillState == 0 && PTE->wasNotesEditBefore &&
            mtPopups.getStepPopupState() != stepPopupNone &&
            (PTE->patternViewMode == 0 || PTE->patternViewMode == 3))
        {
            PTE->wasNotesEditBefore = 0;
            PTE->editParam = cPatternEditor::EditNote;
            PTE->trackerPattern.selectedParam = 0;
            display.refreshControl(PTE->patternControl);

            PTE->focusOnPattern();
        }

        PTE->cancelPopups();
        PTE->dontShowPopupsUntilButtonRelease = 0;

        sequencer.stopManualNotes();
    }
}

//-----------------------------------------------------------------------------------
static void functFx1(uint8_t state)
{
    if (state == buttonPress)
    {
        PTE->setStepButtonState(2, 1);
        PTE->wasNotesEditBefore = 0;
        PTE->previousEditParam = PTE->editParam;
        PTE->editParam = cPatternEditor::EditFx1;
        PTE->trackerPattern.selectedParam = 2;
        display.refreshControl(PTE->patternControl);

        PTE->showActualParamOnBar();
        PTE->cancelPopups();

        if (mtPopups.isNoteKeyboardPopupActive())
        {
            if (!mtPopups.toggleNoteKeyboardPopup())
            {
                PTE->setDefaultScreenFunct();
                PTE->refreshEditState();
            }
        }

        if (PTE->buttons->isButtonPressed(interfaceButtonPattern)) // zmiana widoku na 8 trackow
        {
            PTE->setPatternViewMode(3);
        }
        else
        {
            PTE->changePatternViewMode(3);
        }

        if (PTE->fillState > 0)
        {
            PTE->showFillPopup();
            PTE->trackerPattern.popupMode |= 1;
            return;
        }

        PTE->focusOnPattern();
    }
    else if (state == buttonHold)
    {
    }
    else if (state == buttonRelease)
    {
        PTE->setStepButtonState(2, 0);
        PTE->cancelPopups();
        PTE->dontShowPopupsUntilButtonRelease = 0;

        PTE->showFxInfo();
        PTE->refreshAfterReleaseFx = true;
    }
}

//-----------------------------------------------------------------------------------
static void functFx2(uint8_t state)
{
    if (state == buttonPress)
    {
        PTE->setStepButtonState(3, 1);
        //		PTE->wasNotesEditBefore = 0;
        PTE->previousEditParam = PTE->editParam;
        PTE->editParam = cPatternEditor::EditFx2;
        PTE->trackerPattern.selectedParam = 3;
        display.refreshControl(PTE->patternControl);

        PTE->showActualParamOnBar();
        PTE->cancelPopups();

        if (mtPopups.isNoteKeyboardPopupActive())
        {
            if (!mtPopups.toggleNoteKeyboardPopup())
            {
                PTE->setDefaultScreenFunct();
                PTE->refreshEditState();
            }
        }

        if (PTE->buttons->isButtonPressed(interfaceButtonPattern)) // zmiana widoku na 8 trackow
        {
            PTE->setPatternViewMode(4);
        }
        else
        {
            PTE->changePatternViewMode(4);
        }

        if (PTE->fillState > 0)
        {
            PTE->showFillPopup();
            PTE->trackerPattern.popupMode |= 1;
            return;
        }

        PTE->focusOnPattern();
    }
    else if (state == buttonHold)
    {
    }
    else if (state == buttonRelease)
    {
        PTE->setStepButtonState(3, 0);
        PTE->cancelPopups();
        PTE->dontShowPopupsUntilButtonRelease = 0;

        PTE->showFxInfo();
        PTE->refreshAfterReleaseFx = true;
    }
}

static void functPattern(uint8_t state)
{
    // Shift + Pattern opens the mode list, a second one enters the selected mode
    if (state == buttonPress && PTE->buttons->isButtonPressed(interfaceButtonShift) &&
        PTE->fillState == 0 && PTE->selectedPlace < 0 && !PTE->keyboardManager.getState())
    {
        PTE->matrixPatternBtnConsumed = true;
        if (PTE->padModeListOpen)
            PTE->padModeListConfirm();
        else
            PTE->padModeListShow();
        return;
    }
    if (state == buttonRelease && PTE->matrixPatternBtnConsumed)
    {
        PTE->matrixPatternBtnConsumed = false;
        return;
    }

    if (state == buttonPress)
    {
        if (PTE->fillState == 1)
        {
            return;
        }

        PTE->cancelPopups();
    }
    else if (state == buttonRelease && PTE->patternButtonReleaseActive)
    {
        PTE->setPatternViewMode(0);
        if (sequencer.sequencialSwitch_GetNext() > 0)
        {
            sequencer.sequencialSwitch_SetReady();
        }
    }
    else if (state == buttonRelease)
    {
        PTE->patternButtonReleaseActive = 1;
        if (sequencer.sequencialSwitch_GetNext() > 0)
        {
            sequencer.sequencialSwitch_SetReady();
        }
    }
}

//-----------------------------------------------------------------------------------
//-----------------------------------------------------------------------------------
//-----------------------------------------------------------------------------------
static void functPlayAction()
{
    if (sequencer.getSeqState() == Sequencer::SEQ_STATE_STOP)
    {
        if (PTE->buttons->isButtonPressed(interfaceButtonRec))
        {
            if (PTE->fillState > 0)
            {
                return; // w fill rec wylaczony
            }

            sequencer.recStart();

            if (!sequencer.isSetInternalClock())
            {
                mtPopups.show(0, "Live rec on external clock ready");
            }
            PTE->editMode = 0;

            PTE->refreshEditState();
        }
        else if (PTE->buttons->isButtonPressed(interfaceButtonShift))
        {
            if (isMultiSelection())
            {
                PTE->setPlayheadRangeFromSelection();
                sendSelection();
                sequencer.playSelection(true);
            }
            else
            {
                sequencer.playPattern((uint8_t)getActualStep());
            }
        }
        else
        {
            sequencer.playPattern();
        }
    }
    else if (PTE->buttons->isButtonPressed(interfaceButtonRec))
    {
        if (PTE->fillState > 0)
        {
            return; // w fill rec wylaczony
        }

        sequencer.recEnable(true);
        PTE->editMode = 0;

        PTE->refreshEditState();
    }
    else
    {
        sequencer.stop();

        PTE->trackerPattern.playheadPosition = 0;
        // PTE->trackerPattern.actualStep = 0;
        PTE->refreshPattern();

        // newFileManager.autoSaveWorkspace(1);
    }

    PTE->trackerPattern.selectColumn = 0;
    PTE->focusOnPattern();
}

static void functRecAction(uint8_t state)
{
    if (state == buttonPress)
    {
        if (PTE->fillState == 1)
        {
            return;
        }

        if (PTE->buttons->isButtonPressed(interfaceButtonShift))
        {
            if (mtPopups.getStepPopupState() ==
                stepPopupNone) // ukrywa popup nuta...fx jesli jest wyswietlany
            {
                PTE->showRecordArmingButtons(1, !isSampleTrack(PTE->trackerPattern.actualTrack));
                PTE->setRecArmingFunct(1);
            }
        }
        else
        {
            if (sequencer.isPlay() && !sequencer.isPlayingSelection())
            {
                PTE->trackerPattern.selectState = 1;
                PTE->trackerPattern.selectColumn = 0;
                PTE->isSelectingNow = 0;
            }

            if (sequencer.isRec())
            {
                sequencer.recEnable(false);
                PTE->editMode = 0;
            }
            else
            {
                PTE->editMode = !PTE->editMode;
            }
            PTE->refreshEditState();
        }
    }
    else if (state == buttonRelease)
    {
        //		PTE->refreshEditState();
    }
}

static void functInsertHome(uint8_t state)
{
    if (PTE->fillState > 0)
    {
        return; // w fill wylaczony
    }

    if (state == buttonPress || state == buttonHold)
    {
        if (PTE->buttons->isButtonPressed(interfaceButtonShift))
        {
            // HOME
            if (isMultiSelection())
            {
                PTE->trackerPattern.selectColumn = 0;
                PTE->trackerPattern.selectState = 1;
                PTE->isSelectingNow = 0;

                PTE->trackerPattern.selectStartStep = 0;
                PTE->trackerPattern.selectEndStep = 0;
                PTE->trackerPattern.selectStartTrack = PTE->trackerPattern.actualTrack;
                PTE->trackerPattern.selectEndTrack = PTE->trackerPattern.actualTrack;

                PTE->trackerPattern.actualStep = 0; // zmiana pozycji kursora
            }
            else
            {
                PTE->trackerPattern.actualStep = 0; // zmiana pozycji kursora
            }
        }
        else
        {
            if (PTE->editMode == 1)
            {
                // INSERT
                newFileManager.storePatternUndoRevision();

                sendSelection();
                sequencer.insert(&sequencer.selection);

                newFileManager.setActualPatternStructChanged();
            }
        }

        PTE->refreshPattern();
    }
}

static uint8_t getSelectedElement()
{
    if (PTE->buttons->isButtonPressed(interfaceButtonNote))
    {
        if (PTE->toggledMicVolOnPress)
        {
            PTE->isMicVolView = !PTE->isMicVolView;
            PTE->toggledMicVolOnPress = false;
        }
        return Sequencer::ELEMENTS_NOTES;
    }
    else if (PTE->buttons->isButtonPressed(interfaceButtonInstr))
    {
        return Sequencer::ELEMENTS_INSTRUMENTS;
    }
    else if (PTE->buttons->isButtonPressed(interfaceButtonFx1))
    {
        return PTE->isMicVolView ? Sequencer::ELEMENTS_MICROMOVE : Sequencer::ELEMENTS_FX1;
    }
    else if (PTE->buttons->isButtonPressed(interfaceButtonFx2))
    {
        return PTE->isMicVolView ? Sequencer::ELEMENTS_VOLUME : Sequencer::ELEMENTS_FX2;
    }
    else if (PTE->buttons->isButtonPressed(interfaceButtonPattern))
    {
        return Sequencer::ELEMENTS_ALL_WITH_PREFERENCES;
    }
    else
    {
        return Sequencer::ELEMENTS_ALL_NO_PREFERENCES;
    }
    return Sequencer::ELEMENTS_ALL_NO_PREFERENCES;
}

static void functCopyPaste(uint8_t state)
{
    if (PTE->fillState > 0)
    {
        return; // w fill wylaczony
    }

    if (state == buttonPress)
    {

        if (PTE->editMode == 1)
        {
            newFileManager.storePatternUndoRevision();

            if (PTE->buttons->isButtonPressed(interfaceButtonShift))
            {
                sendPasteSelection();
                sequencer.pasteFromBuffer(getSelectedElement());
                PTE->moveCursorByStep(sequencer.getCopySelectionHeight() - 1);

                newFileManager.setActualPatternStructChanged();
            }
            else
            {
                sendCopySelection();
                sequencer.copyToBuffer();
            }
        }

        PTE->refreshPattern();
        PTE->showPattern(0, PTE->buttons->isButtonPressed(interfaceButtonShift));
        PTE->showLength();
    }
}

static void functDeleteBackspace(uint8_t state)
{
    if (PTE->fillState > 0)
    {
        return; // w fill wylaczony
    }

    if (PTE->melodicMode == cPatternEditor::kPadModeRhythm && PTE->rhythmEraseKey(state))
        return;

    if (state == buttonPress || state == buttonHold)
    {
        const bool padMode = PTE->getPadMode() != cPatternEditor::kPadModeNormal;
        if (PTE->editMode == 1 || padMode) // the pad modes write without Rec
        {
            newFileManager.storePatternUndoRevision();

            // backspace
            if (PTE->buttons->isButtonPressed(interfaceButtonShift))
            {
                if (state == buttonPress)
                {
                    sendSelection();
                    bool backspaceExecuted = sequencer.backspace();
                    if (backspaceExecuted)
                    {
                        if (isMultiSelection())
                        {
                            if (PTE->trackerPattern.selectStartStep > 0)
                            {
                                PTE->trackerPattern.selectStartStep--;
                                PTE->trackerPattern.selectEndStep--;
                                PTE->trackerPattern.actualStep--; // zmiana pozycji kursora
                            }
                        }
                        else
                        {
                            if (PTE->trackerPattern.actualStep > 0)
                                PTE->trackerPattern.actualStep--; // zmiana pozycji kursora
                        }
                    }
                }
            }
            // DELETE
            else
            {
                // wykomentowane bo chyba juz nie aktualne a robi problem
                //				PTE->dontShowPopupsUntilButtonRelease = 1;	// blokuje ponowne
                // pojawianie sie popupu
                // jesli ciagle wcisniety przycisk popupu
                // do czasu release note...fx
                //				if(mtPopups.getStepPopupState() != stepPopupNone) // ukrywa popup
                // nuta...fx jesli jest wyswietlany
                //				{
                //					PTE->insertOnPopupHideDisabled = 1;  // dezaktywuje wstawianie
                // danych na wyjecie z popupow 					PTE->cancelPopups();
                // PTE->insertOnPopupHideDisabled = 0;  // a tu aktywuje spowrotem
                //				}

                sendSelection();
                if (PTE->editParam == cPatternEditor::EditFx2)
                {
                    sequencer.clearSelected(PTE->isMicVolView ? Sequencer::ELEMENTS_VOLUME
                                                              : Sequencer::ELEMENTS_FX1);
                }
                else if (PTE->editParam == cPatternEditor::EditFx1)
                {
                    sequencer.clearSelected(PTE->isMicVolView ? Sequencer::ELEMENTS_MICROMOVE
                                                              : Sequencer::ELEMENTS_FX2);
                }
                else if (PTE->editParam == cPatternEditor::EditNote)
                {
                    sequencer.clearSelected(Sequencer::ELEMENTS_NOTES);
                }
                else
                {
                    sequencer.clearSelected(getSelectedElement());
                }
                if (!padMode)
                    PTE->moveCursorByStep();
            }

            newFileManager.setActualPatternStructChanged();
            if (PTE->melodicMode != 0)
                PTE->melodicAfterDelete();
            if (PTE->matrixMode)
                PTE->lightUpPadBoard();
        }

        PTE->refreshPattern();
    }
}

void changeSelectedStepValue(int16_t value)
{
    switch (PTE->editParam)
    {
        case cPatternEditor::EditNote:
            value = value == 10 ? 12 : (value == -10 ? -12 : value);
            sequencer.changeSelectionNote(value,
                                          PTE->buttons->isButtonPressed(interfaceButtonShift));
            break;

        case cPatternEditor::EditInstr: sequencer.changeSelectionInstrument(value); break;

        case cPatternEditor::EditFx1:
        case cPatternEditor::EditFx2:
        {
            if (PTE->isMicVolView)
            {
                if (PTE->editParam == cPatternEditor::EditFx1)
                {
                    sequencer.changeSelectionMicromove(value);
                }
                else
                {
                    sequencer.changeSelectionVolume(value);
                }
                break;
            }

            uint8_t fx_index = PTE->editParam == cPatternEditor::EditFx1 ? 1 : 0;

            if (PTE->buttons->isButtonPressed(interfaceButtonFx1) ||
                PTE->buttons->isButtonPressed(interfaceButtonFx2))
            {
                sequencer.changeSelectionFxType(fx_index, value);
            }
            else
            {
                sequencer.changeSelectionFxValue(fx_index, value);
            }
            break;
        }
    }
}

void sendSelection()
{
    if (isMultiSelection())
    {
        if (PTE->trackerPattern.selectColumn)
        {
            sequencer.setSelection(0,
                                   PTE->trackerPattern.selectStartTrack,
                                   sequencer.getPatternLength() - 1,
                                   PTE->trackerPattern.selectEndTrack);
        }
        else
        {
            sequencer.setSelection(PTE->trackerPattern.selectStartStep,
                                   PTE->trackerPattern.selectStartTrack,
                                   PTE->trackerPattern.selectEndStep,
                                   PTE->trackerPattern.selectEndTrack);
        }
    }
    else
    {
        sequencer.setSelection(PTE->trackerPattern.actualStep,
                               PTE->trackerPattern.actualTrack,
                               PTE->trackerPattern.actualStep,
                               PTE->trackerPattern.actualTrack);
    }
}

void sendCopySelection()
{
    if (isMultiSelection())
    {
        sequencer.setCopySelection(PTE->trackerPattern.selectStartStep,
                                   PTE->trackerPattern.selectStartTrack,
                                   PTE->trackerPattern.selectEndStep,
                                   PTE->trackerPattern.selectEndTrack);
    }
    else
    {
        sequencer.setCopySelection(PTE->trackerPattern.actualStep,
                                   PTE->trackerPattern.actualTrack,
                                   PTE->trackerPattern.actualStep,
                                   PTE->trackerPattern.actualTrack);
    }
}

void sendPasteSelection()
{
    if (isMultiSelection())
    {
        sequencer.setPasteSelection(PTE->trackerPattern.selectStartStep,
                                    PTE->trackerPattern.selectStartTrack,
                                    PTE->trackerPattern.selectEndStep,
                                    PTE->trackerPattern.selectEndTrack);
    }
    else
    {
        sequencer.setPasteSelection(PTE->trackerPattern.actualStep,
                                    PTE->trackerPattern.actualTrack,
                                    PTE->trackerPattern.actualStep,
                                    PTE->trackerPattern.actualTrack);
    }
}

uint8_t isMultiSelection()
{
    return PTE->trackerPattern.selectState == 2;
}

uint8_t isMultiSelectionOnOneLine()
{
    if (isMultiSelection() &&
        PTE->trackerPattern.selectStartStep == PTE->trackerPattern.selectEndStep)
    {
        return 1;
    }
    return 0;
}

int16_t getActualStep()
{
    return PTE->trackerPattern.actualStep;
}

int16_t getActualTrack()
{
    return PTE->trackerPattern.actualTrack;
}

uint8_t isEditMode()
{
    return PTE->editMode == 1;
}

// ##############################################################################################
// ##########################             PATTERN PARAMS             ############################
// ##############################################################################################
static void functChangePattern(uint8_t state)
{
    if (state == buttonPress)
    {
        PTE->selectedPlace = 0;
        PTE->loadPatternsStatus();
        PTE->unfocusPattern();
        PTE->activateLabelsBorder();
        display.synchronizeRefresh();
    }
    else if (state == buttonRelease)
    {
        if (PTE->selectedPlace == 0)
        {
            PTE->focusOnPattern();
        }

        if (sequencer.sequencialSwitch_GetNext() > 0)
        {
            sequencer.sequencialSwitch_SetReady();
        }
    }
}

static void functChangePatternLength(uint8_t state)
{
    if (state == buttonPress)
    {
        PTE->selectedPlace = 1;
        PTE->unfocusPattern();
        PTE->activateLabelsBorder();
        display.synchronizeRefresh();
    }
    else if (state == buttonRelease)
    {
        if (PTE->selectedPlace == 1)
        {
            PTE->focusOnPattern();
        }
    }
}

static void functChangePatternEditStep(uint8_t state)
{
    if (state == buttonPress)
    {
        PTE->selectedPlace = 2;
        PTE->unfocusPattern();
        PTE->activateLabelsBorder();
        display.synchronizeRefresh();
    }
    else if (state == buttonRelease)
    {
        if (PTE->selectedPlace == 2)
        {
            PTE->focusOnPattern();
        }
    }
}

// ##############################################################################################
// ###############################             PREVIEW          #################################
// ##############################################################################################

static void functPreview()
{
    PTE->refreshEditState();

    PTE->setPlayheadRangeFromSelection();
    sendSelection();
    sequencer.playSelection();
}

// ##############################################################################################
// ###############################             FILL             #################################
// ##############################################################################################

static void functFill()
{
    PTE->padModeListHide(); // the Fill popup uses the same list control
    PTE->fillState = 1;
    PTE->undoRedoButtonReleaseBlocker = 1;
    PTE->trackerPattern.popupMode |= 1;
    PTE->focusOnPattern();

    PTE->showFillPopup();

    PTE->ip->clearButtonsRange(interfaceButton0, interfaceButton7);

    PTE->ip->setButtonObj(interfaceButton6, buttonPress, functFillCancel);
    PTE->ip->setButtonObj(interfaceButton7, buttonPress, functFillApply);

    PTE->ip->setButtonObj(interfaceButton0, buttonPress, functFillAction1);
    PTE->ip->setButtonObj(interfaceButton1, buttonPress, functFillAction2);
    PTE->ip->setButtonObj(interfaceButton2, buttonPress, functFillAction3);
    PTE->ip->setButtonObj(interfaceButton3, buttonPress, functFillAction4);
    PTE->ip->setButtonObj(interfaceButton4, buttonPress, functFillAction5);
    PTE->ip->setButtonObj(interfaceButton5, buttonPress, functFillAction6);
}

static void functFillCancel()
{
    PTE->fillState = 0;
    PTE->selectedPlace = -1;

    PTE->hideFillPopup();

    PTE->start(0);
}

static void functFillApply()
{
    // zatwierdzanie wypelnienia
    if (PTE->fillState)
    {
        newFileManager.storePatternUndoRevision();
        cPatternEditor::strFill* fillData = &PTE->fillData[PTE->getFillDataIdx()];
        //(void) PTE->fillData[PTE->editParam];
        //(void) PTE->fillStep;
        // PTE->fillData[x]		<= przechowuje dane do konfiguracji fill
        // x - (0-3)(PTE->editParam) - co wypelnia - nuta , instr , vol , fx
        // 							type  	 = typ wypelninia (0-3);
        //							from	 = pierwsza wartosc (0-127 - nuty/vol/fx_val , 0-48
        // instr) 							to		 = druga wartosc (jesli potrzebna)
        // param = scala yes/no (0-1) albo typ efektu (0-xx)
        //
        // PTE->fillStep 		<= krok dla filowania
        // PTE->editParam		<= nuta / instr / vol / fx
        //--------------------------------------------------------
        // TU
        sendSelection();
        switch (PTE->editParam)
        {
            case cPatternEditor::EditNote:
                if (fillData->type == 2)
                {
                    sequencer.fillRandomNotes(fillData->fillStep,
                                              fillData->param,
                                              fillData->from,
                                              fillData->to,
                                              fillData->density[fillData->fillStep]);
                }
                else if (fillData->type == 1)
                {
                    sequencer.fillLinearNotes(fillData->fillStep,
                                              fillData->param,
                                              fillData->from,
                                              fillData->to,
                                              fillData->density[fillData->fillStep]);
                }
                else if (fillData->type == 0)
                {
                    sequencer.fillLinearNotes(fillData->fillStep,
                                              fillData->param,
                                              fillData->from,
                                              fillData->from,
                                              fillData->density[fillData->fillStep]);
                }

                break;
            case cPatternEditor::EditInstr:
                if (fillData->type == 0)
                {
                    sequencer.fillLinearInstruments(fillData->fillStep,
                                                    fillData->from,
                                                    fillData->from,
                                                    fillData->density[fillData->fillStep]);
                }
                else if (fillData->type == 1)
                {
                    sequencer.fillLinearInstruments(fillData->fillStep,
                                                    fillData->from,
                                                    fillData->to,
                                                    fillData->density[fillData->fillStep]);
                }
                else if (fillData->type == 2)
                {
                    sequencer.fillRandomInstruments(fillData->fillStep,
                                                    fillData->from,
                                                    fillData->to,
                                                    fillData->density[fillData->fillStep]);
                }

                break;

            case cPatternEditor::EditFx1:
            case cPatternEditor::EditFx2:
            {
                if (PTE->isMicVolView)
                {
                    if (PTE->editParam == cPatternEditor::EditFx1)
                    {
                        if (fillData->type == 0)
                        {
                            sequencer.fillLinearMicromove(fillData->fillStep,
                                                          fillData->from,
                                                          fillData->from,
                                                          fillData->density[fillData->fillStep]);
                        }
                        else if (fillData->type == 1)
                        {
                            sequencer.fillLinearMicromove(fillData->fillStep,
                                                          fillData->from,
                                                          fillData->to,
                                                          fillData->density[fillData->fillStep]);
                        }
                        else if (fillData->type == 2)
                        {
                            sequencer.fillRandomMicromove(fillData->fillStep,
                                                          fillData->from,
                                                          fillData->to,
                                                          fillData->density[fillData->fillStep]);
                        }
                    }
                    else
                    {
                        if (fillData->type == 0)
                        {
                            sequencer.fillLinearVolume(fillData->fillStep,
                                                       fillData->from,
                                                       fillData->from,
                                                       fillData->density[fillData->fillStep]);
                        }
                        else if (fillData->type == 1)
                        {
                            sequencer.fillLinearVolume(fillData->fillStep,
                                                       fillData->from,
                                                       fillData->to,
                                                       fillData->density[fillData->fillStep]);
                        }
                        else if (fillData->type == 2)
                        {
                            sequencer.fillRandomVolume(fillData->fillStep,
                                                       fillData->from,
                                                       fillData->to,
                                                       fillData->density[fillData->fillStep]);
                        }
                    }
                    break;
                }

                uint8_t fx_index = PTE->editParam == cPatternEditor::EditFx1 ? 1 : 0;

                if (fillData->type == 0)
                {
                    sequencer.fillLinearFx(fx_index,
                                           fillData->fillStep,
                                           fillData->param,
                                           fillData->from,
                                           fillData->from,
                                           fillData->density[fillData->fillStep]);
                }
                else if (fillData->type == 1)
                {
                    sequencer.fillLinearFx(fx_index,
                                           fillData->fillStep,
                                           fillData->param,
                                           fillData->from,
                                           fillData->to,
                                           fillData->density[fillData->fillStep]);
                }
                else if (fillData->type == 2)
                {
                    sequencer.fillRandomFx(fx_index,
                                           fillData->fillStep,
                                           fillData->param,
                                           fillData->from,
                                           fillData->to,
                                           fillData->density[fillData->fillStep]);
                }

                break;
            }
            default: break;
        }

        //--------------------------------------------------------
        functFillCancel();
        newFileManager.setActualPatternStructChanged();
    }
}

static void functFillAction1()
{
    PTE->changeFillDataByActionButton(0);
    PTE->setFillPlace(0);
    PTE->activateFillPopupBorder();
}

static void functFillAction2()
{
    PTE->changeFillDataByActionButton(1);
    PTE->setFillPlace(1);
    PTE->activateFillPopupBorder();
}

static void functFillAction3()
{
    PTE->changeFillDataByActionButton(2);
    PTE->setFillPlace(2);
    PTE->activateFillPopupBorder();
}

static void functFillAction4()
{
    PTE->changeFillDataByActionButton(3);
    PTE->setFillPlace(3);
    PTE->activateFillPopupBorder();
}

static void functFillAction5()
{
    PTE->changeFillDataByActionButton(4);
    PTE->setFillPlace(4);
    PTE->activateFillPopupBorder();
}

static void functFillAction6()
{
    PTE->changeFillDataByActionButton(5);
    PTE->setFillPlace(5);
    PTE->activateFillPopupBorder();
}

// ##############################################################################################
// ###############################       EXPORT SELECTION       #################################
// ##############################################################################################
//  Eksport do pliku zaznaczenia - wywolanie klawiatury i podpiecie funkcji klawiatury i exportu
static void functExportSelection()
{
    if (mtConfig.midi.clkIn != 0)
    {
        PTE->showClockWarning();
        PTE->setClockWarningScreenFunct();
        return;
    }
    else
    {
        PTE->saveClockConfig = 0;
    }

    PTE->exportSelection();
}

void cPatternEditor::setClockWarningScreenFunct()
{
    ip->setButtonObj(interfaceButton6, functClockWarningPopupButtons);
    ip->setButtonObj(interfaceButton7, functClockWarningPopupButtons);
}

static void functClockWarningPopupButtons(uint8_t button, uint8_t state)
{
    if (state != buttonPress)
    {
        return;
    }

    if (button == interfaceButton7)
    {
        functCancelKeyboard();
    }
    else if (button == interfaceButton6)
    {
        PTE->saveClockConfig = 255;
        PTE->exportSelection();
    }
}

void cPatternEditor::exportSelection()
{
    char localPatch[255];
    uint16_t cnt = 1;
    char keyboardName[MAX_NAME_LENGTH];

    FileSystem* fileSystem = TrackerImpl::getInstance()->getPlatform()->getFileSystem();

    do
    {
        sprintf(keyboardName, "Selection%04d", cnt);
        sprintf(localPatch,
                "Export/%s/Selection/%s.wav",
                newFileManager.getCurrentProjectName(),
                keyboardName);
        cnt++;
        if (cnt > 9999)
        {
            break;
        }
    } while (fileSystem->exists(localPatch));

    PTE->keyboardManager.fillName(keyboardName);
    PTE->keyboardManager.activateKeyboard(PROJECT_NAME_SIZE - 1);
    PTE->showKeyboardExport();
    PTE->setKeyboardExportFunctions();
}

// Auto name klawiatury exportu
static void functAutoNameKeyboard()
{
    PTE->keyboardManager.setRandomName();
}

// Cancel Export - wraca do podstawowego okna
static void functCancelKeyboard()
{
    PTE->setDefaultScreenFunct();
    PTE->setSwitchModuleFunct();
    PTE->hideKeyboardExport();
    PTE->refreshEditState();
    PTE->keyboardManager.deactivateKeyboard();
}

// Zatwierdzenie nazwy - rozpoczęcie exportu
static void functConfirmExport()
{
    char localPatch[255];

    sprintf(localPatch, "Export/%s/Selection", newFileManager.getCurrentProjectName());

    FileSystem* fileSystem = TrackerImpl::getInstance()->getPlatform()->getFileSystem();

    if (!fileSystem->exists(localPatch))
    {
        fileSystem->mkdir(0, localPatch);
    }

    sprintf(localPatch,
            "Export/%s/Selection/%s.wav",
            newFileManager.getCurrentProjectName(),
            PTE->keyboardManager.getName());

    if (fileSystem->exists(localPatch))
    {
        PTE->setOverwriteRenderFunct();
        PTE->showOverwriteExportDialog();
    }
    else
    {
        PTE->startExportSelection();
    }
}

// Zatwierdzenie nazwy - rozpoczęcie exportu - po nim zaladowanie instrumentu
static void functConfirmExportLoad()
{
    functConfirmExport();
    PTE->isLoadAfterSave = true;
}

// Zatwierdzenie znaku w klawiaturze
static void functEnterKeyExport()
{
    PTE->keyboardManager.confirmKey();
}

// Modyfikacja zaznaczenia znaku w klawiaturze
static void functLeftKeyboard()
{
    PTE->keyboardManager.makeMove('a');
}

// Modyfikacja zaznaczenia znaku w klawiaturze
static void functRightKeyboard()
{
    PTE->keyboardManager.makeMove('d');
}

// Modyfikacja zaznaczenia znaku w klawiaturze
static void functUpKeyboard()
{
    PTE->keyboardManager.makeMove('w');
}

// Modyfikacja zaznaczenia znaku w klawiaturze
static void functDownKeyboard()
{
    PTE->keyboardManager.makeMove('s');
}

// Backspace znaku z przycisku delete
static void functDeleteKeyboard()
{
    PTE->keyboardManager.makeBackspace();
}

// Zatwierdzenie znaku z przycisku insert
static void functInsertKeyboard()
{
    PTE->keyboardManager.confirmKey();
}

// Nadpisz istniejący plik
static void functOverwriteExportFile()
{
    PTE->hideOverwriteExportDialog();
    PTE->startExportSelection();
}

// Nie nadpisuj istniejącego pliku - zmien nazwę
static void functCancelOverwriteExportFile()
{
    char localPatch[PATCH_SIZE];
    char keyboardName[33];
    uint16_t cnt = 1;
    strcpy(keyboardName, PTE->keyboardManager.getName());

    FileSystem* fileSystem = TrackerImpl::getInstance()->getPlatform()->getFileSystem();

    if (strlen(keyboardName) <= 27) // 33 - 1(na zero) - 5 znakow na _%04d
    {
        do
        {
            sprintf(keyboardName, "%s_%04d", PTE->keyboardManager.getName(), cnt);
            sprintf(localPatch,
                    "Export/%s/Selection/%s.wav",
                    newFileManager.getCurrentProjectName(),
                    keyboardName);
            if (++cnt > 9999)
                break;
        } while (fileSystem->exists(localPatch));
    }

    PTE->isLoadAfterSave = false;
    PTE->keyboardManager.fillName(keyboardName);
    PTE->keyboardManager.activateKeyboard(PROJECT_NAME_SIZE - 1);

    PTE->hideOverwriteExportDialog();
    PTE->ip->unblockAllInputs();
    PTE->setKeyboardExportFunctions();
}

// ##############################################################################################
// ###############################          NAME PATTERN        #################################
// ##############################################################################################

static void functConfirmNamePattern()
{
    newFileManager.getPatternsMetadata()->setPatternName(mtProject.values.actualPattern,
                                                         PTE->keyboardManager.getName());
    functCancelKeyboard();
}

static void functConfirmNameTrack()
{
    if (PTE->trackerPattern.actualTrack < kSampleTracks)
    {
        strncpy(mtProject.values.TrackNames[PTE->trackerPattern.actualTrack],
                PTE->keyboardManager.getName(),
                TRACK_NAME_LENGTH);
        mtProject.values.TrackNames[PTE->trackerPattern.actualTrack][TRACK_NAME_LENGTH] = 0;

        newFileManager.setProjectStructChanged();
    }
    else if (PTE->trackerPattern.actualTrack < getProjectMaxTracks())
    {
        strncpy(mtProject.values.midiTrackNames[PTE->trackerPattern.actualTrack - kSampleTracks],
                PTE->keyboardManager.getName(),
                TRACK_NAME_LENGTH);
        mtProject.values
          .midiTrackNames[PTE->trackerPattern.actualTrack - kSampleTracks][TRACK_NAME_LENGTH] = 0;

        newFileManager.setProjectStructChanged();
    }

    functCancelKeyboard();
}

static void functNamePattern()
{
    snprintf(PTE->cTitlePattern,
             sizeof(PTE->cTitlePattern),
             "Edit Pattern %d Name",
             mtProject.values.actualPattern);

    PTE->titleBar->setTitle(PTE->cTitlePattern);

    char* patternName =
      newFileManager.getPatternsMetadata()->getPatternName(mtProject.values.actualPattern);

    PTE->keyboardManager.fillName(patternName);
    PTE->keyboardManager.activateKeyboard(PATTERN_NAME_LENGTH);
    PTE->showKeyboardNameEdit(PTE->cTitlePattern, true);
    PTE->setKeyboardNamePatternFunctions(functConfirmNamePattern, true);
}

static void functNameTrack()
{
    if (PTE->trackerPattern.actualTrack >= kAllTracks)
    {
        return;
    }

    snprintf(PTE->cTitlePattern,
             sizeof(PTE->cTitlePattern),
             "Edit Track %d Name",
             PTE->trackerPattern.actualTrack + 1);

    PTE->titleBar->setTitle(PTE->cTitlePattern);

    char* trackName =
      PTE->trackerPattern.actualTrack < kSampleTracks
        ? mtProject.values.TrackNames[PTE->trackerPattern.actualTrack]
        : mtProject.values.midiTrackNames[PTE->trackerPattern.actualTrack - kSampleTracks];

    PTE->keyboardManager.fillName(trackName);
    PTE->keyboardManager.activateKeyboard(TRACK_NAME_LENGTH);
    PTE->showKeyboardNameEdit(PTE->cTitlePattern, false);
    PTE->setKeyboardNamePatternFunctions(functConfirmNameTrack, false);
}
// ##############################################################################################
// ###############################            INVERT            #################################
// ##############################################################################################
static void functInvert()
{
    newFileManager.storePatternUndoRevision();

    sendSelection();
    sequencer.invertSelectedSteps(getSelectedElement());

    PTE->refreshPattern();

    newFileManager.setActualPatternStructChanged();
}

// ##############################################################################################
// ###############################       Duplicate pattern      #################################
// ##############################################################################################
static void functDuplicatePattern()
{
    if (sequencer.getPatternToUI()->track[0].length > (Sequencer::MAXSTEP / 2))
    {
        mtPopups.show(0, "Pattern is too long to make this operation.");
        return;
    }

    newFileManager.storePatternUndoRevision();

    // sendSelection();
    if (!sequencer.duplicatePattern())
    {
        // bląd
    }

    PTE->refreshPattern();

    newFileManager.setActualPatternStructChanged();
}

// ##############################################################################################
// ###############################         Expand pattern       #################################
// ##############################################################################################
static void functExpandPattern()
{
    if (sequencer.getPatternToUI()->track[0].length > (Sequencer::MAXSTEP / 2))
    {
        mtPopups.show(0, "Pattern is too long to make this operation.");
        return;
    }

    newFileManager.storePatternUndoRevision();

    // sendSelection();
    if (!sequencer.expandPattern())
    {
        // bląd
    }

    PTE->refreshPattern();

    newFileManager.setActualPatternStructChanged();
}

// ##############################################################################################
// ###############################         Shrink pattern       #################################
// ##############################################################################################
static void functShrinkPattern()
{
    if (sequencer.getPatternToUI()->track[0].length < 1)
    {
        mtPopups.show(0, "Pattern is too short to make this operation.");
        return;
    }

    newFileManager.storePatternUndoRevision();

    // sendSelection();
    if (!sequencer.shrinkPattern())
    {
        // bląd
    }

    PTE->refreshPattern();

    newFileManager.setActualPatternStructChanged();
}

// ##############################################################################################
// ###############################          Copy pattern		   #################################
// ##############################################################################################
static void functCopyPattern()
{
    sendCopySelection(); // < tylko w celu zapelnienia struktury zaznaczenia zrodla
    sequencer.copyToBuffer();
}

// ##############################################################################################
// ###############################          Paste pattern	   #################################
// ##############################################################################################
static void functPastePattern()
{
    newFileManager.storePatternUndoRevision();

    sendPasteSelection();
    sequencer.pasteFromBuffer(Sequencer::ELEMENTS_ALL_WITH_PREFERENCES);

    PTE->refreshPattern();

    newFileManager.setActualPatternStructChanged();
}

// ##############################################################################################
// ###############################            TRANSPOSE		   #################################
// ##############################################################################################
//  static void functTranspose(uint8_t state)
//{
//	//--------------------------------------------------------
//	//TU
////	if(state == buttonPress) functRamTest(1);
////	else if(state == buttonRelease) functRamTest(0);
//
//
//	//--------------------------------------------------------
//	return 1;
//}

// ##############################################################################################
// ###############################                         	   #################################
// ##############################################################################################

// ##############################################################################################
// ###############################            UNDO		   #################################
// ##############################################################################################
static void functUndo(uint8_t state)
{
    return functUndoRedo(state, true);
}

static void functRedo(uint8_t state)
{
    return functUndoRedo(state, false);
}

static void functUndoRedo(uint8_t state, bool undo)
{
    PTE->rhythmTakeOpen = false;
    if (state == buttonPress)
    {
        PTE->selectedPlace = undo ? 5 : 6;
        PTE->unfocusPattern();
        PTE->activateLabelsBorder();
        display.synchronizeRefresh();

        PTE->undoRedoButtonReleaseBlocker = 0;
    }
    else if (state == buttonRelease)
    {

        if (PTE->undoRedoButtonReleaseBlocker)
        {
            PTE->undoRedoButtonReleaseBlocker = 0;
            return;
        }

        if (PTE->selectedPlace == 5 || PTE->selectedPlace == 6)
        {
            PTE->focusOnPattern();
        }

        if (PTE->undoRedoOpen)
        {
            PTE->undoRedoOpen = 0; // zerujemy na release
        }
        else if (undo)
        {
            newFileManager.undoPattern();
        }
        else
        {
            newFileManager.redoPattern();
        }

        PTE->focusOnActual();
        PTE->refreshPattern();
        PTE->showPattern();
        PTE->showLength();
        if (PTE->getPadMode() != cPatternEditor::kPadModeNormal)
            PTE->lightUpPadBoard(); // MATRIX PROTOTYPE: pads show the restored pattern
        if (PTE->matrixMode)
            PTE->matrixKitAfterUndo(undo);
        if (PTE->melodicMode != 0)
            PTE->melodicAfterUndo();
    }
}

static void functUndoRedoOnLeftRight(int8_t dir)
{
    if (dir > 0)
    {
        newFileManager.redoPattern();
        PTE->undoRedoOpen = 1;
    }
    else if (dir < 0)
    {
        newFileManager.undoPattern();
        PTE->undoRedoOpen = 1;
    }

    PTE->focusOnActual();
    PTE->refreshPattern();
    PTE->showPattern();
    PTE->showLength();
    if (PTE->getPadMode() != cPatternEditor::kPadModeNormal)
        PTE->lightUpPadBoard(); // MATRIX PROTOTYPE: pads show the restored pattern
    if (PTE->matrixMode)
        PTE->matrixKitAfterUndo(dir < 0);
    if (PTE->melodicMode != 0)
        PTE->melodicAfterUndo();
}

// ##############################################################################################
// ###############################          PAD BOARD           #################################
// ##############################################################################################

void cPatternEditor::loadPatternsStatus()
{
    patternOccupyMap = 0;

    for (size_t pattern = 0; pattern < interfacePadsCount; pattern++)
    {
#ifdef OLD_VERSISION
        uint16_t data = mtProject.values.allPatternsBitmask[pattern] |
                        (mtProject.values.allPatternsBitmaskMidi[pattern] << 8);

        for (size_t track = 0; track < kAllTracks; track++)
        {
            if ((data & (1 << track)))
            {
                patternOccupyMap |= uint64_t(1) << pattern;
                break;
            }
        }
#endif
        const uint16_t activeMask = static_cast<uint16_t>((1u << getProjectMaxTracks()) - 1u);
        const uint16_t data =
          static_cast<uint16_t>(mtProject.values.allPatternsBitmask[pattern]) |
          (static_cast<uint16_t>(mtProject.values.allPatternsBitmaskMidi[pattern]) << 8);

        if ((data & activeMask) != 0)
        {
            patternOccupyMap |= uint64_t(1) << pattern;
        }
    }
}

void cPatternEditor::lightUpPadBoard()
{
    padsBacklight.clearGlobalPads(1, 1, 0);

    //--------------------------------------------

    if (selectedPlace >= 0)
    {
        switch (selectedPlace)
        {
            case 0:
            {
                for (int pad = 0; pad < interfacePadsCount; pad++)
                {
                    if (pad == mtProject.values.actualPattern - 1)
                    {
                        padsBacklight.setBackLayer(1, mtConfig.values.padsLightFront, pad);
                    }
                    else if ((patternOccupyMap & (uint64_t(1) << pad)))
                    {
                        padsBacklight.setBackLayer(1, mtConfig.values.padsLightBack, pad);
                    }
                }
                break;
            }
            case 1:
            {
                uint8_t temp_length = sequencer.getPatternToUI()->track[0].length;
                if (temp_length < 3 || temp_length > 191)
                    break;
                padsBacklight.setBackLayer(
                  1, mtConfig.values.padsLightBack, mapClamped<int>(temp_length, 3, 191, 0, 47));
                break;
            }
            case 2:
            {
                padsBacklight.setBackLayer(
                  1, mtConfig.values.padsLightBack, mtProject.values.patternEditStep);
                break;
            }
        }

        return;
    }

    //--------------------------------------------

    if (padModeListOpen)
    {
        padModeListLightUp();
        return;
    }

    if (matrixMode && mtPopups.getStepPopupState() == stepPopupNone && fillState == 0)
    {
        matrixLightUp();
        return;
    }
    if (melodicMode != 0 && mtPopups.getStepPopupState() == stepPopupNone && fillState == 0)
    {
        melodicLightUp();
        return;
    }

    if (editMode > 0 || sequencer.isRec())
    {
        Sequencer::strPattern* seq = sequencer.getPatternToUI();

        int8_t show_note =
          seq->track[trackerPattern.actualTrack].step[trackerPattern.actualStep].note;

        switch (editParam)
        {
            case EditNote:
            {
                bool isBeatSlice =
                  mtProject.values.lastUsedInstrument < kSampleInstrumentsCount &&
                  mtProject.instrument[mtProject.values.lastUsedInstrument].playMode ==
                    playModeBeatSlice;

                if (isBeatSlice)
                {
                    for (uint8_t pad = 0;
                         pad <
                         mtProject.instrument[mtProject.values.lastUsedInstrument].sliceNumber;
                         pad++)
                    {
                        padsBacklight.setBackLayer(1, mtConfig.values.padsLightBack, pad);
                    }
                }

                if (show_note < 0)
                    break;

                if (isBeatSlice)
                {
                    padsBacklight.setFrontLayer(1,
                                                mtConfig.values.padsLightFront,
                                                padToBeatNoteConverter.getPadForNote(show_note));
                }
                else
                {
                    if (mtPadBoard.countPadsWithNote(show_note, padsTempData))
                    {
                        for (uint8_t i = 0; i < 48; i++)
                        {
                            if (padsTempData[i])
                            {
                                padsBacklight.setBackLayer(1, mtConfig.values.padsLightBack, i);
                            }
                        }
                    }
                }

                break;
            }

            case EditInstr:
            {
                if (show_note < 0)
                    break;

                int8_t show_instr =
                  seq->track[trackerPattern.actualTrack].step[trackerPattern.actualStep].instrument;

                if (show_instr >= 0 && show_instr <= 47)
                {
                    padsBacklight.setBackLayer(1, mtConfig.values.padsLightBack, show_instr);
                }

                break;
            }

            case EditFx1:
            case EditFx2:
            {
                uint8_t show_fx = 0;

                if (isMicVolView)
                {
                    Sequencer::strPattern::strTrack::strStep& tempStep =
                      seq->track[trackerPattern.actualTrack].step[trackerPattern.actualStep];
                    int8_t val = (editParam == EditFx1) ? tempStep.micromove : tempStep.volume;
                    if (val >= 0 && val <= 100)
                    {
                        show_fx = roundf(map<float>((float)val, 0.0f, 100.0f, 0.0f, 47.0f));
                        padsBacklight.setBackLayer(1, mtConfig.values.padsLightBack, show_fx);
                    }
                    break;
                }

                if (mtPopups.getStepPopupState() != stepPopupNone)
                {
                    show_fx = mtPopups.getStepPopupValue();

                    if (show_fx < 0 || show_fx > FX_MAX)
                        break;

                    padsBacklight.setBackLayer(1, mtConfig.values.padsLightBack, show_fx);
                }
                else
                {
                    uint8_t fx_index = PTE->editParam == EditFx1 ? 1 : 0;

                    if (seq->track[trackerPattern.actualTrack]
                          .step[trackerPattern.actualStep]
                          .fx[fx_index]
                          .type != 0)
                    {
                        // co pokazywac na padach:
                        if (buttons->isButtonPressed(interfaceButtonFx1) ||
                            buttons->isButtonPressed(interfaceButtonFx2))
                        {
                            show_fx =
                              interfaceGlobals.fxIdToName(seq->track[trackerPattern.actualTrack]
                                                            .step[trackerPattern.actualStep]
                                                            .fx[fx_index]
                                                            .type); // typ
                            if (show_fx > FX_MAX)
                                break;
                        }
                        else
                        {
                            Sequencer::strPattern::strTrack::strStep& tempStep =
                              seq->track[trackerPattern.actualTrack]
                                .step[trackerPattern.actualStep];

                            show_fx = tempStep.fx[fx_index].value; // wartosc
                            if (show_fx > sequencer.getFxMax(tempStep.fx[fx_index].type))
                            {
                                break;
                            }

                            int lastHandledPad =
                              std::min(47,
                                       sequencer.getFxMax(tempStep.fx[fx_index].type) -
                                         sequencer.getFxMin(tempStep.fx[fx_index].type));

                            float showFxTemp =
                              map<float>((float)show_fx,
                                         sequencer.getFxMin(tempStep.fx[fx_index].type),
                                         sequencer.getFxMax(tempStep.fx[fx_index].type),
                                         0,
                                         lastHandledPad);

                            show_fx = roundf(showFxTemp);
                        }

                        padsBacklight.setBackLayer(1, mtConfig.values.padsLightBack, show_fx);
                    }
                }
                break;
            }
            default: break;
        }
    }
    else if (mtConfig.general.padPreviewInPatternEdit != padPreviewModeOff)
    {
        Sequencer::strPattern* seq = sequencer.getPatternToUI();
        bool patternMode = (mtConfig.general.padPreviewInPatternEdit == padPreviewModePattern);

        for (int track = patternMode ? 0 : trackerPattern.actualTrack;
             track < (patternMode ? getProjectMaxTracks() : trackerPattern.actualTrack + 1);
             track++)
        {
            int8_t show_note = seq->track[track].step[trackerPattern.actualStep].note;

            if (show_note < 0)
            {
                continue;
            }

            switch (editParam)
            {
                case EditNote:

                    if (mtPadBoard.countPadsWithNote(show_note, padsTempData))
                    {
                        for (uint8_t i = 0; i < 48; i++)
                        {
                            if (padsTempData[i])
                            {
                                padsBacklight.setBackLayer(1, mtConfig.values.padsLightBack, i);
                            }
                        }
                    }

                    break;
                case EditInstr:
                    int8_t show_instr =
                      seq->track[track].step[trackerPattern.actualStep].instrument;

                    if (show_instr >= 0 && show_instr <= 47)
                    {
                        padsBacklight.setBackLayer(1, mtConfig.values.padsLightBack, show_instr);
                    }

                    break;
            }
        }
    }
}

// tracker mini middle button
static void functMiniMiddle(uint8_t state)
{
    // oblsuga klawiatury
    if (PTE->keyboardManager.getState())
    {
        return;
    }

    // obsluga przyciskow pod ekranem
    if (PTE->selectedPlace >= 0)
    {
        return;
    }

    // obluga popupu fill
    if (PTE->fillState > 0)
    {
        return;
    }

    // tryb zielony = prewiew stepa
    if (PTE->editMode != 1 && !sequencer.isRec())
    {
        if (state != buttonPress)
        {
            return;
        }

        functPreview();

        return;
    }

    if (sequencer.isRec())
    {
        return;
    }

    switch (PTE->editParam)
    {
        case cPatternEditor::EditNote: // nuta
        {
            // xxx niedorobione
            bool isBeatSlice = mtProject.values.lastUsedInstrument < kSampleInstrumentsCount &&
                               mtProject.instrument[mtProject.values.lastUsedInstrument].playMode ==
                                 playModeBeatSlice;
            uint8_t noteFromPad = isBeatSlice
                                    ? /*padToBeatNoteConverter.getNoteFromPad(pad)*/ mtProject
                                        .values.lastUsedNote // <<<< tu moze byc zle
                                    : mtProject.values.lastUsedNote;

            sendSelection();
            if (isMultiSelectionOnOneLine())
            {
                if (state == buttonPress)
                {
                    sequencer.handleNoteOn(Sequencer::GRID_OUTSIDE_PATTERN,
                                           noteFromPad,
                                           127,
                                           mtProject.values.lastUsedNote + 100);
                }
                else if (state == buttonRelease)
                {
                    sequencer.handleNoteOff(Sequencer::GRID_OUTSIDE_PATTERN,
                                            noteFromPad,
                                            0,
                                            mtProject.values.lastUsedNote + 100);
                }
            }
            else
            {
                if (state == buttonPress)
                {
                    sequencer.setSelectionNote(noteFromPad);
                }
            }

            break;
        }

        case cPatternEditor::EditInstr: // instrument
        {
            if (state == buttonPress)
            {
                sendSelection();
                sequencer.setSelectionInstrument(mtProject.values.lastUsedInstrument);
            }
            break;
        }

        case cPatternEditor::EditFx1: // fx1
        case cPatternEditor::EditFx2: // fx2
        {
            if (state == buttonPress)
            {
                sendSelection();

                if (PTE->isMicVolView)
                {
                    if (PTE->editParam == cPatternEditor::EditFx1)
                    {
                        sequencer.changeSelectionMicromove(0);
                    }
                    else
                    {
                        sequencer.changeSelectionVolume(0);
                    }
                    break;
                }

                uint8_t fx_index = PTE->editParam == cPatternEditor::EditFx1 ? 1 : 0;

                if ((PTE->buttons->isButtonPressed(interfaceButtonFx1) ||
                     PTE->buttons->isButtonPressed(
                       interfaceButtonFx2))) //&& mtPopups.getStepPopupState() == stepPopupNone)
                {
                    PTE->dontShowPopupsUntilButtonRelease = 1;
                    sequencer.setSelectionFxType(fx_index,
                                                 interfaceGlobals.fxIDs[PTE->getPreviousUsedFx()]);
                }
                else
                {
                    sequencer.changeSelectionFxValue(fx_index, 0);
                }
            }
            break;
        }

        default: break;
    }

    if (state == buttonPress)
    {
        if (!isMultiSelection())
            PTE->moveCursorByStep();

        PTE->lightUpPadBoard();
        PTE->refreshPattern();
    }
    else if (state == buttonRelease)
    {
        if (isMultiSelectionOnOneLine() && sequencer.noMoreRecOpen())
        {
            PTE->moveCursorByStepParallel();
        }

        PTE->showActualParamOnBar();
        PTE->lightUpPadBoard();
        PTE->refreshPattern();
    }
}

// The pad board has more pads than there are FX; the last pads select nothing.
static void setSelectionFxTypeFromPad(uint8_t fxIndex, uint8_t pad)
{
    if (pad >= FX_COUNT)
    {
        return;
    }

    sequencer.setSelectionFxType(fxIndex, interfaceGlobals.fxIDs[pad]);
}

static void functPads(uint8_t pad, uint8_t state, int16_t velo)
{
    (void)velo;

    if (PTE->keyboardManager.getState())
    {
        PTE->keyboardManager.onPadChange(pad, state);
        return;
    }

    // obsługa przycisków pod ekranem (na poczatku bo dziala tez bez editmode)
    if (PTE->selectedPlace >= 0)
    {
        switch (PTE->selectedPlace)
        {
            case 0:
                PTE->setActualPattern(pad + 1);
                PTE->showPattern();
                PTE->loadPatternsStatus();
                break;
            case 1:
                PTE->setActualPatternLength(mapClamped<int>(pad, 0, 47, 3, 191));
                newFileManager.setActualPatternStructChanged();
                PTE->showLength();
                break;
            case 2:
                PTE->setActualPatternEditStep(pad);
                newFileManager.setProjectStructChanged();
                PTE->showStep();
                break;
        }

        PTE->melodicReleaseHeld(); // the release of a held pad may end up here
        PTE->lightUpPadBoard();

        return;
    }

    if (PTE->padModeListOpen)
    {
        PTE->padModeListPad(pad, state);
        return;
    }

    if (PTE->melodicMode != 0 && mtPopups.getStepPopupState() == stepPopupNone && PTE->fillState == 0)
    {
        PTE->melodicPadEvent(pad, state);
        return;
    }

    // MATRIX PROTOTYPE: pads are owned by the matrix sub-mode (unless a native popup is open, D-14)
    if (PTE->matrixMode && mtPopups.getStepPopupState() == stepPopupNone && PTE->fillState == 0)
    {
        PTE->matrixPadEvent(pad, state);
        return;
    }

    // obsluga podswietlenia
    if (state == buttonRelease)
    {
        padsBacklight.setFrontLayer(0, 0, pad);
    }
    else if (state == buttonPress)
    {
        padsBacklight.setFrontLayer(1, mtConfig.values.padsLightFront, pad);
    }
    else
    {
        return;
    }

    // tryb zielony = granie na padach
    if (PTE->editMode != 1 && !sequencer.isRec())
    {
        sendSelection();

        bool isBeatSlice =
          mtProject.values.lastUsedInstrument < kSampleInstrumentsCount &&
          mtProject.instrument[mtProject.values.lastUsedInstrument].playMode == playModeBeatSlice;

        uint8_t noteToPlay = mtPadBoard.getNoteFromPad(pad, isBeatSlice);

        if (PTE->editParam == cPatternEditor::EditInstr)
        {
            mtProject.values.lastUsedInstrument = pad;
            noteToPlay = sequencer.getSelectionFirstNote();
        }

        if (state == buttonPress)
        {
            sequencer.handleNoteOn(Sequencer::GRID_INSIDE_PATTERN, noteToPlay, -1, pad);
        }
        else if (state == buttonRelease)
        {
            //			uint8_t noteFromPad = mtPadBoard.getNoteFromPad(pad);
            sequencer.handleNoteOff(Sequencer::GRID_INSIDE_PATTERN, noteToPlay, 0, pad);
        }
        return;
    }

    // obluga popupow fill/randomise
    if (PTE->fillState > 0)
    {
        if (state == buttonPress)
        {
            PTE->changneFillDataByPad(pad);
        }
        return;
    }

    // zabezpeczenie przed modyfikowaniem nie widocznych parametrow
    if (PTE->patternViewMode > 0 && !(PTE->patternViewMode & (1 << PTE->editParam)))
    {
        return;
    }

    // tryb czerwony = wprowadzanie danych
    if (PTE->editMode == 1 || sequencer.isRec())
    {

        switch (PTE->editParam)
        {
            case cPatternEditor::EditNote: // nuta
            {
                bool isBeatSlice =
                  mtProject.values.lastUsedInstrument < kSampleInstrumentsCount &&
                  mtProject.instrument[mtProject.values.lastUsedInstrument].playMode ==
                    playModeBeatSlice;
                uint8_t noteFromPad = mtPadBoard.getNoteFromPad(pad, isBeatSlice);
                if (sequencer.isRec())
                {
                    sendSelection();
                    if (state == buttonPress)
                    {
                        sequencer.handleNoteOn(
                          Sequencer::GRID_OUTSIDE_PATTERN, noteFromPad, 127, pad);
                    }
                    else if (state == buttonRelease)
                    {
                        sequencer.handleNoteOff(
                          Sequencer::GRID_OUTSIDE_PATTERN, noteFromPad, 0, pad);
                    }
                }
                else
                {
                    sendSelection();
                    if (isMultiSelectionOnOneLine())
                    {
                        if (state == buttonPress)
                        {
                            sequencer.handleNoteOn(
                              Sequencer::GRID_OUTSIDE_PATTERN, noteFromPad, 127, pad);
                        }
                        else if (state == buttonRelease)
                        {
                            sequencer.handleNoteOff(
                              Sequencer::GRID_OUTSIDE_PATTERN, noteFromPad, 0, pad);
                        }
                    }
                    else
                    {
                        if (state == buttonPress)
                        {
                            sequencer.setSelectionNote(noteFromPad);
                        }
                    }
                }
                break;
            }

            case cPatternEditor::EditInstr: // instrument
            {

                if (sequencer.isRec())
                {
                    sendSelection();
                    if (state == buttonPress)
                    {
                        //					sequencer.setSelectionInstrument(pad);

                        sequencer.handleNoteOn(Sequencer::GRID_INSIDE_PATTERN_INSTRUMENT,
                                               Sequencer::STEP_NOTE_DEFAULT,
                                               127,
                                               pad);
                    }
                    else if (state == buttonRelease)
                    {

                        sequencer.handleNoteOff(Sequencer::GRID_INSIDE_PATTERN_INSTRUMENT,
                                                Sequencer::STEP_NOTE_DEFAULT,
                                                0,
                                                pad);
                    }
                }
                else
                {
                    if (state == buttonPress)
                    {
                        sendSelection();

                        int instrumentToSet =
                          PTE->isSelectionOrCursorInMidiTracks()
                            ? MIDI_INSTRUMENTS_START_IDX + (pad % kMidiInstrumentsCount)
                            : pad;
                        sequencer.setSelectionInstrument(instrumentToSet);
                    }
                }
                break;
            }

            case cPatternEditor::EditFx1: // fx1
            case cPatternEditor::EditFx2: // fx2
            {
                if (state == buttonPress)
                {
                    sendSelection();

                    if (PTE->isMicVolView)
                    {
                        if (PTE->editParam == cPatternEditor::EditFx1)
                        {
                            sequencer.setSelectionMicromoveByPad(pad);
                        }
                        else
                        {
                            sequencer.setSelectionVolumeByPad(pad);
                        }
                        break;
                    }

                    uint8_t fx_index = PTE->editParam == cPatternEditor::EditFx1 ? 1 : 0;

                    if ((PTE->buttons->isButtonPressed(interfaceButtonFx1) ||
                         PTE->buttons->isButtonPressed(
                           interfaceButtonFx2))) //&& mtPopups.getStepPopupState() == stepPopupNone)
                    {
                        PTE->dontShowPopupsUntilButtonRelease = 1;
                        setSelectionFxTypeFromPad(fx_index, pad);
                    }
                    else
                    {
                        sequencer.setSelectionFxValueByPad(fx_index, pad);
                    }
                }
                break;
            }

            default: break;
        }

        if (state == buttonPress)
        {
            if (!isMultiSelection())
            {
                PTE->moveCursorByStep();
            }
            PTE->lightUpPadBoard();

            PTE->refreshPattern();
        }
        else if (state == buttonRelease)
        {
            if (isMultiSelectionOnOneLine() && sequencer.noMoreRecOpen())
            {
                PTE->moveCursorByStepParallel();
            }

            PTE->showActualParamOnBar();
            PTE->lightUpPadBoard();
            PTE->refreshPattern();
        }
    }
}

// ##############################################################################################
// ###############################       STEP POPUPS            #################################
// ##############################################################################################

void cPatternEditor::setStepButtonState(uint8_t button, uint8_t state)
{
    if (state)
    {
        if (mtPopups.getStepPopupState() != stepPopupNone ||
            buttons->isButtonPressed(interfaceButtonShift) ||
            buttons->isButtonPressed(interfaceButtonPattern) ||
            PTE->dontShowPopupsUntilButtonRelease)
        {
            return;
        }

        if (stepButtonsState[0] || stepButtonsState[1] || stepButtonsState[2] ||
            stepButtonsState[3])
        {
            return;
        }

        stepButtonsState[button] = 1;
        stepButtonsTimer[button] = 0;
    }
    else
    {
        stepButtonsState[button] = 0;
    }
}

void cPatternEditor::showNotePopup()
{
    if (PTE->fillState == 1)
    {
        return;
    }

    if (PTE->toggledMicVolOnPress)
    {
        PTE->isMicVolView = !PTE->isMicVolView;
        PTE->toggledMicVolOnPress = false;
        PTE->refreshPattern();
    }

    int8_t noteIdxSelect =
#ifdef TRACKER_MINI
      mtPopups.getNoteKeyboardFirstPadIdx();
#else
      sequencer.getPatternToUI()
        ->track[PTE->trackerPattern.actualTrack]
        .step[PTE->trackerPattern.actualStep]
        .note;
    if (noteIdxSelect >= 0 && mtPadBoard.countPadsWithNote(noteIdxSelect, PTE->padsTempData))
    {
        for (uint8_t i = 0; i < 48; i++)
        {
            if (PTE->padsTempData[i])
            {
                noteIdxSelect = i;
            }
        }
    }
    else
    {
        noteIdxSelect = -1;
    }
#endif

    mtPopups.showStepPopup(stepPopupNote, noteIdxSelect);
}

void cPatternEditor::showInstrumentPopup()
{
    if (PTE->fillState == 1)
    {
        return;
    }

    songTimer.hide();
    hideActualParamOnBar();

    // odswiezenie paternu bez danych zakrytych przez popup
    PTE->trackerPattern.popupMode |= 2;
    display.refreshControl(PTE->patternControl);

    if (trackerPattern.actualTrack >= kSampleTracks)
    {
        mtPopups.showStepPopup(stepPopupOnlySynthAndMidiInstr, mtProject.values.lastUsedInstrument);
    }
    else
    {
        mtPopups.showStepPopup(stepPopupInstr, mtProject.values.lastUsedInstrument);
    }
}

void cPatternEditor::showFx1Popup()
{
    if (PTE->fillState == 1 || PTE->isMicVolView)
    {
        return;
    }

    songTimer.hide();
    hideActualParamOnBar();

    PTE->ip->clearButton(interfaceButtonFx1);

    // odswiezenie paternu bez danych zakrytych przez popup
    PTE->trackerPattern.popupMode |= 2;
    if (mtConfig.interface.fxPopupDescription)
    {
        PTE->trackerPattern.popupMode |= 4;
    }
    display.refreshControl(PTE->patternControl);

    setPreviousUsedFx(PTE->getStepFx());
    mtPopups.showStepPopup(stepPopupFx, getPreviousUsedFx()); // PTE->getStepFx()
}

void cPatternEditor::showFx2Popup()
{
    if (PTE->fillState == 1 || PTE->isMicVolView)
    {
        return;
    }

    songTimer.hide();
    hideActualParamOnBar();

    PTE->ip->clearButton(interfaceButtonFx2);

    // odswiezenie paternu bez danych zakrytych przez popup
    PTE->trackerPattern.popupMode |= 2;
    if (mtConfig.interface.fxPopupDescription)
        PTE->trackerPattern.popupMode |= 4;
    display.refreshControl(PTE->patternControl);

    setPreviousUsedFx(PTE->getStepFx());
    mtPopups.showStepPopup(stepPopupFx, getPreviousUsedFx()); // PTE->getStepFx()
}

void cPatternEditor::focusOnPattern()
{
    PTE->selectedPlace = -1;
    PTE->activateLabelsBorder();

    PTE->lightUpPadBoard();

    if (!PTE->editMode)
    {
        if (sequencer.isRec())
        {
            activateRedSelection();
        }
        else
        {
            activateGreenSelection();
        }
    }
    else
    {
        activateRedSelection();
    }

    display.refreshControl(patternControl);
}

void cPatternEditor::unfocusPattern()
{
    lightUpPadBoard();

    deactivateSelection();

    display.refreshControl(patternControl);
}

// ##############################################################################################
// ###############################                              #################################
// ##############################################################################################
void cPatternEditor::setPatternViewMode(uint8_t param)
{
    if (param == 0) // wroc do starego widoku domyslnego
    {
        if (PTE->patternViewChanged == 0)
        {
            PTE->patternViewMode = 0;
            PTE->focusOnActual();
            display.setControlValue(PTE->patternControl, PTE->patternViewMode);
            display.refreshControl(PTE->patternControl);
        }
        else
        {
            PTE->patternViewChanged = 0;
        }

        selectedParams[0] = 0;
        selectedParams[1] = 0;

        return;
    }

    if (selectedParams[0] == 0 ||
        (selectedParams[0] > 0 &&
         buttons->isButtonPressed((interfaceButtonNote - 1) + selectedParams[0]) == 0))
    {
        selectedParams[0] = param;
        selectedParams[1] = 0;
    }
    else if (selectedParams[1] == 0 && selectedParams[0] != param)
    {
        selectedParams[1] = param;
    }
    else if (selectedParams[1] != param)
    {
        selectedParams[0] = selectedParams[1];
        selectedParams[1] = param;
    }

    PTE->patternViewMode = 0;
    if (selectedParams[0] > 0)
        PTE->patternViewMode = (1 << (selectedParams[0] - 1));
    if (selectedParams[1] > 0)
        PTE->patternViewMode |= (1 << (selectedParams[1] - 1));

    PTE->patternViewChanged = 1;
    PTE->focusOnActual();
    display.setControlValue(PTE->patternControl, PTE->patternViewMode);
    display.refreshControl(PTE->patternControl);
}

void cPatternEditor::changePatternViewMode(uint8_t param)
{
    if (patternViewMode == 0 || param == 0)
        return; // standardowy widok 4 parametrow
    if (patternViewMode & (1 << (param - 1)))
        return; // juz widac wybrany parametr to nic nie rob

    uint8_t param_count = (patternViewMode & 1) + ((patternViewMode >> 1) & 1) +
                          ((patternViewMode >> 2) & 1) + ((patternViewMode >> 3) & 1);

    if (param_count > 1)
        patternViewMode = (1 << (param - 1)) | (1 << (previousEditParam));
    else if (param_count == 1)
        patternViewMode = (1 << (param - 1));
    else
        return;

    display.setControlValue(PTE->patternControl, PTE->patternViewMode);
    display.refreshControl(PTE->patternControl);
}

void cPatternEditor::refreshLastUsedInstrument()
{
    Sequencer::strPattern* seq = sequencer.getPatternToUI();
    Sequencer::strPattern::strTrack::strStep* actualStep =
      &seq->track[PTE->trackerPattern.actualTrack].step[PTE->trackerPattern.actualStep];

    if (actualStep->note >= 0)
    {
        mtProject.values.lastUsedNote = actualStep->note;

#if GUI_HANDLE_SYNTH
        int kMaxInstruments =
          kSampleInstrumentsCount + kMidiInstrumentsCount + kSynthInstrumentsCount - 1;
#else
        int kMaxInstruments = kSampleInstrumentsCount + kMidiInstrumentsCount - 1;
#endif
        mtProject.values.lastUsedInstrument =
          clamp<int>(actualStep->instrument, 0, kMaxInstruments);
    }
}

static void functSwitchModule(uint8_t button)
{
    newFileManager.saveWorkspacePatternNow(mtProject.values.actualPattern);

    PTE->eventFunct(eventSwitchModule, PTE, &button, 0);
}

// ##############################################################################################
// ########################        ROZSZEZONE PRZYCISKI POD EKRANEM         #####################
// ##############################################################################################

// pierwsza strona akcji
void cPatternEditor::setActionButtonPage1Funct()
{
    ip->clearButtonsRange(interfaceButton0, interfaceButton6);

    ip->setButtonObj(interfaceButton0, functChangePattern);
    ip->setButtonObj(interfaceButton1, functChangePatternLength);
    const bool gamepad = melodicMode == kPadModeGamepad;
    if (melodicMode == kPadModeAlpha)
        ip->setButtonObj(interfaceButton2, buttonPress, functAlphaKeyboard);
    else if (gamepad) // no step jump nor Fill in this mode, Preview takes F3
        ip->setButtonObj(interfaceButton2, buttonPress, functPreview);
    else
        ip->setButtonObj(interfaceButton2, functChangePatternEditStep);

    if (editMode)
    {
        if (!gamepad)
        {
            ip->setButtonObj(interfaceButton3, buttonPress, functFill);
            ip->setButtonObj(interfaceButton4, buttonPress, functPreview);
        }
        ip->setButtonObj(interfaceButton5, functUndo);
        ip->setButtonObj(interfaceButton6, functRedo);
    }
    else
    {
        if (!gamepad)
            ip->setButtonObj(interfaceButton4, buttonPress, functPreview);
        if (getPadMode() != kPadModeNormal) // T-01: the pad modes write without Rec
        {
            ip->setButtonObj(interfaceButton5, functUndo);
            ip->setButtonObj(interfaceButton6, functRedo);
        }
    }

    ip->setButtonObj(interfaceButton7, buttonPress, functNextActionButtonPage);
}

// druga strona akcji
void cPatternEditor::setActionButtonPage2Funct()
{
    ip->clearButtonsRange(interfaceButton0, interfaceButton6);

    if (editMode)
    {
        ip->setButtonObj(interfaceButton0, buttonPress, functExportSelection);
        ip->setButtonObj(interfaceButton1, buttonPress, functInvert);
        ip->setButtonObj(interfaceButton2, buttonPress, functDuplicatePattern);
        ip->setButtonObj(interfaceButton3, buttonPress, functExpandPattern);
        ip->setButtonObj(interfaceButton4, buttonPress, functShrinkPattern);
        ip->setButtonObj(interfaceButton5, buttonPress, functCopyPattern);
        ip->setButtonObj(interfaceButton6, buttonPress, functPastePattern);
    }
    else
    {
    }

    ip->setButtonObj(interfaceButton7, buttonPress, functNextActionButtonPage);
}

// third buttons page
void cPatternEditor::setActionButtonPage3Funct()
{
    ip->clearButtonsRange(interfaceButton0, interfaceButton6);

    ip->setButtonObj(interfaceButton0, buttonPress, functNamePattern);
    ip->setButtonObj(interfaceButton1, buttonPress, functNameTrack);

    ip->setButtonObj(interfaceButton7, buttonPress, functNextActionButtonPage);
}

// odsiwez przypisanie akcji oraz grafike przyciskow pod ekranem
void cPatternEditor::refreshActualActionButtonPage()
{
    ip->clearButtonsRange(interfaceButton0, interfaceButton7);

    if (melodicMode == kPadModeRhythm)
    {
        actualActionButtonsPage = 0; // no "More" page in this mode
        setActionButtonRhythmFunct();
        showActionButtonRhythmLabels();
        return;
    }

    // Matrix on tracks 1 to 4: the kit replaces the first page, the two others stay native
    const bool kit = matrixOnKit();
    matrixKitShownTrack = kit ? trackerPattern.actualTrack : -1;
    if (kit && actualActionButtonsPage == 0)
    {
        setActionButtonMatrixKitFunct();
        showActionButtonMatrixKitLabels();
        return;
    }

    switch (actualActionButtonsPage)
    {
        case 0:
        {
            setActionButtonPage1Funct();
            showActionButtonPage1Labels();
            break;
        }
        case 1:
        {
            setActionButtonPage2Funct();
            showActionButtonPage2Labels();
            break;
        }
        case 2:
        {
            setActionButtonPage3Funct();
            showActionButtonPage3Labels();
            break;
        }
        default: break;
    }

    if (matrixMode && !kit) // F5 = Tap Drum on every page
    {
        ip->setButtonObj(interfaceButton4, functMatrixTapDrum);
        display.setControlText(label[4], "Tap Drum");
        display.setControlText2(label[4], "");
        display.setControlValue(label[4], 0);
        display.setControlColors(label[4], display.getTheme().activeLabelsColors);
        display.refreshControl(label[4]);
        display.synchronizeRefresh();
    }
}

void cPatternEditor::setPreviousUsedFx(uint8_t newValue)
{
    mtProject.values.lastUsedFx = newValue;
}

uint8_t cPatternEditor::getPreviousUsedFx()
{
    return mtProject.values.lastUsedFx;
}

void cPatternEditor::setPreviousUsedFxValue(uint8_t newValue)
{
    previousFxValue = newValue;
}

uint8_t cPatternEditor::getPreviousUsedFxValue()
{
    return previousFxValue;
}

static void functNextActionButtonPage()
{
    bool anyPushed = false;
    for (uint8_t button = interfaceButton0; button < interfaceButton7; button++)
    {
        if (PTE->buttons->isButtonPressed(button))
        {
            anyPushed = true;
        }
    }

    if (anyPushed)
    {
        return;
    }

    PTE->actualActionButtonsPage++;
    if (PTE->actualActionButtonsPage > PTE->actionButtonsPagesCount - 1)
    {
        PTE->actualActionButtonsPage = 0;
    }

    PTE->refreshActualActionButtonPage();
}

// ##############################################################################################
// ###############################                              #################################
// ##############################################################################################

static void functMenu(uint8_t state)
{
    if (state == buttonPress)
    {
        if (mtPopups.isNoteKeyboardPopupActive())
        {
            mtPopups.toggleNoteKeyboardPopup();
            PTE->setDefaultScreenFunct();
            PTE->refreshEditState();
        }

        mtMenuPopup.showModulePopup(PTE);
    }
    else if (state == buttonRelease)
    {
        mtMenuPopup.hideModulePopup(PTE);
    }
}

// ##############################################################################################
// ###############################   MATRIX PROTOTYPE (throwaway)   #############################
// ##############################################################################################
// Shift + Pattern: enter / leave. Pads: 12 columns x 4 rows, pad = row * 12 + col.
// Columns 0-7 = 32 steps of the current page of the selected track.
// Row 3 (bottom), columns 8-11 = pages 1-4. Other function pads are unused.
// A pad turns a trig on or off by writing only step.note (and step.instrument when it turns
// the trig on). fx[0], fx[1], volume and micromove are never touched.

static constexpr uint8_t kMatrixCols = 12;
static constexpr uint8_t kMatrixStepCols = 8;
static constexpr uint8_t kMatrixRows = 4;
static constexpr uint8_t kMatrixStepsPerPage = kMatrixStepCols * kMatrixRows; // 32
static constexpr uint8_t kMatrixPages = 4;
static constexpr uint8_t kMatrixLayerTrig = 0;
static constexpr uint8_t kMatrixLayerVelocity = 1;
static constexpr uint8_t kMatrixLayerMicro = 2;
static constexpr uint8_t kMatrixLayerChance = 3;
static constexpr uint8_t kMatrixLayerRoll = 4;
static constexpr uint8_t kMatrixLayerGate = 5;
static constexpr uint8_t kMatrixLayerPan = 6;
static constexpr uint8_t kMatrixLayerReverse = 7;
static constexpr uint8_t kMatrixLayerLp = 8;
static constexpr uint8_t kMatrixLayerDelay = 9;
static constexpr uint8_t kMatrixLayerReverb = 10;
static constexpr uint8_t kMatrixLayerCcA = 11;
static constexpr uint8_t kMatrixLayerCcB = 12;
static constexpr uint8_t kMatrixLayerCcC = 13;
static constexpr uint8_t kMatrixLayerCcD = 14;
static constexpr uint8_t kMatrixLayerCcE = 15;
static constexpr uint8_t kMatrixLayerCcF = 16;
static constexpr uint8_t kMatrixLayerHp = 17;
static constexpr uint8_t kMatrixLayerBp = 18;
static constexpr uint8_t kMatrixLayerOverdrive = 19;
static constexpr uint8_t kMatrixLayerPosition = 20;
static constexpr uint8_t kMatrixLayerSlice = 21;
static constexpr uint8_t kMatrixLayerGlide = 22;
static constexpr uint8_t kMatrixLayerNone = strMtConfig::strCommonValues::kMatrixLayerNone;
static constexpr uint8_t kMatrixLayerSlots = strMtConfig::strCommonValues::kMatrixLayerSlots;
static constexpr uint8_t kMatrixLayerOptionCount = strMtConfig::strCommonValues::kMatrixLayerOptionCount;
static const char* const kMatrixLayerNames[kMatrixLayerOptionCount] = {
  "Trig", "Velocity", "Microtiming", "Chance", "Roll", "Gate",
  "Panning", "Reverse", "LP Filter", "Delay", "Reverb", "CC A",
  "CC B", "CC C", "CC D", "CC E", "CC F", "HP Filter",
  "BP Filter", "Overdrive", "Position", "Slice", "Glide", "None"
};

// pad of a layer: rows 0-2, columns 8-11 of the 4x4 zone
static inline uint8_t matrixLayerPadIndex(uint8_t layer)
{
    return (layer / 4) * kMatrixCols + kMatrixStepCols + (layer % 4);
}

// ---- FX layers: slots are allocated per step (a step holds two FX types at most) ----
// Display order: FX1 = fx[1], FX2 = fx[0]. FX1 comes first.

// slot of the step that holds this type, -1 if none
static int8_t matrixFindFxSlot(const Sequencer::strPattern::strTrack::strStep& step, uint8_t type)
{
    for (int8_t slot = 1; slot >= 0; slot--)
    {
        if (step.fx[slot].type == type)
            return slot;
    }
    return -1;
}

// FX of a step in display order (FX1 then FX2), "Roll + Gate"; skipType is left out. When the
// names do not fit in len, falls back to the letters shown in the pattern ("R+q").
static void matrixFxListLabel(char* out,
                              size_t len,
                              const Sequencer::strPattern::strTrack::strStep& step,
                              uint8_t skipType)
{
    using Fx = Sequencer::strFxConsts;
    const char* names[2] = { nullptr, nullptr };
    char letters[2] = { 0, 0 };
    uint8_t n = 0;
    for (int8_t slot = 1; slot >= 0; slot--)
    {
        uint8_t type = step.fx[slot].type;
        if (type == Fx::FX_TYPE_NONE || type == skipType)
            continue;
        uint8_t id = interfaceGlobals.fxIdToName(type);
        letters[n] = interfaceGlobals.fxNames[id][0];
        switch (type) // same names as the layers, else the native short name
        {
            case Fx::FX_TYPE_GATE_LENGTH: names[n] = "Gate"; break;
            case Fx::FX_TYPE_REVERSE_PLAYBACK: names[n] = "Reverse"; break;
            case Fx::FX_TYPE_FILTER_LOWPASS: names[n] = "LP Filter"; break;
            case Fx::FX_TYPE_FILTER_HIGHPASS: names[n] = "HP Filter"; break;
            case Fx::FX_TYPE_FILTER_BANDPASS: names[n] = "BP Filter"; break;
            case Fx::FX_TYPE_DELAY_SEND: names[n] = "Delay"; break;
            case Fx::FX_TYPE_REVERB_SEND: names[n] = "Reverb"; break;
            case Fx::FX_TYPE_SEND_CC_A: names[n] = "CC A"; break;
            case Fx::FX_TYPE_SEND_CC_B: names[n] = "CC B"; break;
            case Fx::FX_TYPE_SEND_CC_C: names[n] = "CC C"; break;
            case Fx::FX_TYPE_SEND_CC_D: names[n] = "CC D"; break;
            case Fx::FX_TYPE_SEND_CC_E: names[n] = "CC E"; break;
            case Fx::FX_TYPE_SEND_CC_F: names[n] = "CC F"; break;
            default: names[n] = interfaceGlobals.fxShortNames[id]; break;
        }
        n++;
    }

    out[0] = 0;
    if (n == 0)
        return;
    int written = (n == 2) ? snprintf(out, len, "%s + %s", names[0], names[1])
                           : snprintf(out, len, "%s", names[0]);
    if (written < (int)len)
        return;
    if (n == 2)
        snprintf(out, len, "%c+%c", letters[0], letters[1]);
    else
        snprintf(out, len, "%c", letters[0]);
}

// slot to write this type on a step: its own slot, else a free one (preferably the slot the type
// already uses elsewhere on the track), else -1 = both slots hold other types
static int8_t matrixAllocFxSlot(const Sequencer::strPattern::strTrack& tr,
                                const Sequencer::strPattern::strTrack::strStep& step,
                                uint8_t type)
{
    int8_t own = matrixFindFxSlot(step, type);
    if (own >= 0)
        return own;

    bool free0 = step.fx[0].type == Sequencer::strFxConsts::FX_TYPE_NONE;
    bool free1 = step.fx[1].type == Sequencer::strFxConsts::FX_TYPE_NONE;
    if (free0 && free1)
    {
        for (uint16_t s = 0; s <= tr.length && s <= Sequencer::MAXSTEP; s++)
        {
            int8_t used = matrixFindFxSlot(tr.step[s], type);
            if (used >= 0)
                return used;
        }
        return 1;
    }
    return free1 ? 1 : (free0 ? 0 : -1);
}

// Chance: an absent FX plays always, so it reads as 100 %
static int16_t matrixChanceValue(const Sequencer::strPattern::strTrack::strStep& step)
{
    int8_t slot = matrixFindFxSlot(step, Sequencer::strFxConsts::FX_TYPE_CHANCE);
    return slot >= 0 ? step.fx[slot].value : (int16_t)Sequencer::strFxConsts::CHANCE_PROB_MAX;
}

// same scale and jumps as the native changeSelectionFxValue():
// 0-100 %, Group with Last, Not Last, Play n / Skip m, Skip n / Play m
static int16_t matrixChanceMove(int16_t cur, int16_t value)
{
    using Fx = Sequencer::strFxConsts;
    const int probMax = Fx::CHANCE_PROB_MAX;
    const int groupLast = Fx::CHANCE_GROUP_WITH_LAST;
    const int notLast = Fx::CHANCE_NOT_LAST;
    const int cycleStart = Fx::CHANCE_PLAY_SKIP_START;
    const int cycleSteps = Fx::CHANCE_CYCLE_STEPS;
    const int maxValue = Fx::CHANCE_MAX;

    if (value >= -1 && value <= 1)
        return clamp<int>(cur + value, 0, maxValue);

    if (value > 1)
    {
        if (cur < probMax)
            return std::min<int>(cur + value, probMax);
        if (cur == probMax)
            return groupLast;
        if (cur == groupLast)
            return notLast;
        if (cur == notLast)
            return cycleStart;
        return std::min<int>(cur + cycleSteps, maxValue);
    }

    if (cur <= probMax)
        return std::max<int>(cur + value, 0);
    if (cur == groupLast)
        return probMax;
    if (cur == notLast)
        return groupLast;
    if (cur < cycleStart + cycleSteps)
        return notLast;
    return cur - cycleSteps;
}

static void matrixChanceLabel(char* out, size_t len, int16_t val)
{
    using Fx = Sequencer::strFxConsts;
    const int cycleSteps = Fx::CHANCE_CYCLE_STEPS;
    const int playSkip = Fx::CHANCE_PLAY_SKIP_START;
    const int skipPlay = Fx::CHANCE_SKIP_PLAY_START;

    if (val <= (int)Fx::CHANCE_PROB_MAX)
        snprintf(out, len, " : %d%%", (int)val);
    else if (val == (int)Fx::CHANCE_GROUP_WITH_LAST)
        snprintf(out, len, " : Group w. Last");
    else if (val == (int)Fx::CHANCE_NOT_LAST)
        snprintf(out, len, " : Not Last");
    else
    {
        bool play = val < skipPlay;
        int idx = val - (play ? playSkip : skipPlay);
        snprintf(out,
                 len,
                 play ? " : Play %d/Skip %d" : " : Skip %d/Play %d",
                 1 + idx / cycleSteps,
                 1 + idx % cycleSteps);
    }
}

// Roll: absent or period 0 reads as 0 (no roll). Flam preset = v2 (2 hits/step, volDown).
static constexpr uint8_t kMatrixRollStride = Sequencer::strFxConsts::ROLL_PERIOD_MAX + 1; // 9
static constexpr uint8_t kMatrixRollTypes = Sequencer::strFxConsts::rollNoteDir_max + 1;  // 6
static constexpr uint8_t kMatrixRollActiveMax =
  Sequencer::strFxConsts::ROLL_PERIOD_MAX * kMatrixRollTypes; // 48
static constexpr uint8_t kMatrixRollFlamValue =
  Sequencer::strFxConsts::rollType_volDown * kMatrixRollStride +
  Sequencer::strFxConsts::ROLL_PERIOD_1_2; // v2 (11)

static int16_t matrixRollValue(const Sequencer::strPattern::strTrack::strStep& step)
{
    int8_t slot = matrixFindFxSlot(step, Sequencer::strFxConsts::FX_TYPE_ROLL);
    if (slot < 0)
        return 0;
    uint8_t v = step.fx[slot].value;
    return (v % kMatrixRollStride == Sequencer::strFxConsts::ROLL_PERIOD_NONE) ? 0 : (int16_t)v;
}

// Dense index 0 = none, 1..48 = active values skipping dead *0 periods (v0, V0, n0, N0, R0).
// Slow turn (|value| == 1): step through periods/types. Fast turn (|value| > 1): jump by roll type.
static int16_t matrixRollMove(int16_t cur, int16_t value)
{
    using Fx = Sequencer::strFxConsts;
    int idx = 0;
    if (cur > 0 && (cur % kMatrixRollStride) != Fx::ROLL_PERIOD_NONE)
        idx = (cur / kMatrixRollStride) * Fx::ROLL_PERIOD_MAX + (cur % kMatrixRollStride);

    int nextIdx = idx;
    if (value >= -1 && value <= 1)
    {
        nextIdx = clamp<int>(idx + value, 0, kMatrixRollActiveMax);
    }
    else if (value > 1)
    {
        nextIdx = (idx == 0) ? 1 : std::min<int>(idx + Fx::ROLL_PERIOD_MAX, kMatrixRollActiveMax);
    }
    else
    {
        nextIdx = (idx <= Fx::ROLL_PERIOD_MAX) ? 0 : (idx - Fx::ROLL_PERIOD_MAX);
    }

    if (nextIdx <= 0)
        return 0;
    int z = nextIdx - 1;
    return (z / Fx::ROLL_PERIOD_MAX) * kMatrixRollStride + (z % Fx::ROLL_PERIOD_MAX) + 1;
}

static void matrixRollLabel(char* out, size_t len, int16_t val)
{
    static constexpr uint8_t kPeriods[kMatrixRollStride] = {0, 1, 2, 3, 4, 6, 8, 12, 16};
    static constexpr char kTypes[kMatrixRollTypes] = {' ', 'v', 'V', 'n', 'N', 'R'};

    uint8_t period = (val > 0) ? (uint8_t)(val % kMatrixRollStride) : 0;
    if (period == 0)
    {
        snprintf(out, len, " : none");
        return;
    }
    if (val == kMatrixRollFlamValue)
    {
        snprintf(out, len, " : v2 (Flam)");
        return;
    }
    uint8_t type = (uint8_t)(val / kMatrixRollStride);
    char tc = (type < kMatrixRollTypes) ? kTypes[type] : '?';
    if (tc == ' ')
        snprintf(out, len, " : %u", kPeriods[period]);
    else
        snprintf(out, len, " : %c%u", tc, kPeriods[period]);
}

// Gate Length: 0..100 % (0..47 microsteps), absent = 101 (free / infinite note length).
static constexpr int16_t kMatrixGateAbsent = 101;

static int16_t matrixGateValue(const Sequencer::strPattern::strTrack::strStep& step)
{
    int8_t slot = matrixFindFxSlot(step, Sequencer::strFxConsts::FX_TYPE_GATE_LENGTH);
    return (slot >= 0) ? clamp<int>(step.fx[slot].value, 0, 100) : kMatrixGateAbsent;
}

static int16_t matrixGateMove(int16_t cur, int16_t value)
{
    return clamp<int>(cur + value, 0, kMatrixGateAbsent);
}

static void matrixGateLabel(char* out, size_t len, int16_t val)
{
    if (val >= kMatrixGateAbsent)
        snprintf(out, len, " : none");
    else
        snprintf(out, len, " : %d%%", (int)val);
}

// Panning: native 0..100 (displayed -50..+50). Absent = 50 (center); returning to 50 frees the slot.
static constexpr int16_t kMatrixPanCenter = 50;

static int16_t matrixPanValue(const Sequencer::strPattern::strTrack::strStep& step)
{
    int8_t slot = matrixFindFxSlot(step, Sequencer::strFxConsts::FX_TYPE_PANNING);
    return (slot >= 0) ? clamp<int>(step.fx[slot].value, 0, 100) : kMatrixPanCenter;
}

static void matrixPanLabel(char* out, size_t len, int16_t val, bool hasFx)
{
    int16_t centered = val - kMatrixPanCenter;
    if (!hasFx)
        snprintf(out, len, " : 0 (none)");
    else if (centered > 0)
        snprintf(out, len, " : +%d", (int)centered);
    else
        snprintf(out, len, " : %d", (int)centered);
}

// Reverse: binary FX (FX_TYPE_REVERSE_PLAYBACK, 1 = <<<, absent = none).
static bool matrixReverseActive(const Sequencer::strPattern::strTrack::strStep& step)
{
    int8_t slot = matrixFindFxSlot(step, Sequencer::strFxConsts::FX_TYPE_REVERSE_PLAYBACK);
    return (slot >= 0 && step.fx[slot].value > 0);
}

// Simple 0..maxVal FX layers (LP Filter, Delay send, Reverb send, CC A).
// Absent = -1 (none); turning below 0 removes the FX and frees its slot.
static bool matrixRangeFxSpec(uint8_t layer, uint8_t& fxType, int16_t& maxVal)
{
    using Fx = Sequencer::strFxConsts;
    switch (layer)
    {
        case kMatrixLayerLp: fxType = Fx::FX_TYPE_FILTER_LOWPASS; maxVal = 100; return true;
        case kMatrixLayerDelay: fxType = Fx::FX_TYPE_DELAY_SEND; maxVal = 100; return true;
        case kMatrixLayerReverb: fxType = Fx::FX_TYPE_REVERB_SEND; maxVal = 100; return true;
        case kMatrixLayerCcA: fxType = Fx::FX_TYPE_SEND_CC_A; maxVal = 127; return true;
        case kMatrixLayerCcB: fxType = Fx::FX_TYPE_SEND_CC_B; maxVal = 127; return true;
        case kMatrixLayerCcC: fxType = Fx::FX_TYPE_SEND_CC_C; maxVal = 127; return true;
        case kMatrixLayerCcD: fxType = Fx::FX_TYPE_SEND_CC_D; maxVal = 127; return true;
        case kMatrixLayerCcE: fxType = Fx::FX_TYPE_SEND_CC_E; maxVal = 127; return true;
        case kMatrixLayerCcF: fxType = Fx::FX_TYPE_SEND_CC_F; maxVal = 127; return true;
        case kMatrixLayerHp: fxType = Fx::FX_TYPE_FILTER_HIGHPASS; maxVal = 100; return true;
        case kMatrixLayerBp: fxType = Fx::FX_TYPE_FILTER_BANDPASS; maxVal = 100; return true;
        case kMatrixLayerOverdrive: fxType = Fx::FX_TYPE_OVERDRIVE; maxVal = 100; return true;
        case kMatrixLayerPosition: fxType = Fx::FX_TYPE_POSITION; maxVal = 100; return true;
        case kMatrixLayerSlice: fxType = Fx::FX_TYPE_SAMPLE_SLICE; maxVal = 47; return true;
        case kMatrixLayerGlide: fxType = Fx::FX_TYPE_GLIDE; maxVal = 100; return true;
        default: return false;
    }
}

// FX type written by a layer, FX_TYPE_NONE for Trig, Velocity and Microtiming
static uint8_t matrixLayerFxType(uint8_t layer)
{
    using Fx = Sequencer::strFxConsts;
    uint8_t fxType = Fx::FX_TYPE_NONE;
    int16_t maxVal = 0;
    if (matrixRangeFxSpec(layer, fxType, maxVal))
        return fxType;
    switch (layer)
    {
        case kMatrixLayerChance: return Fx::FX_TYPE_CHANCE;
        case kMatrixLayerRoll: return Fx::FX_TYPE_ROLL;
        case kMatrixLayerGate: return Fx::FX_TYPE_GATE_LENGTH;
        case kMatrixLayerPan: return Fx::FX_TYPE_PANNING;
        case kMatrixLayerReverse: return Fx::FX_TYPE_REVERSE_PLAYBACK;
        default: return Fx::FX_TYPE_NONE;
    }
}

static int16_t matrixRangeFxValue(const Sequencer::strPattern::strTrack::strStep& step,
                                  uint8_t fxType,
                                  int16_t maxVal)
{
    int8_t slot = matrixFindFxSlot(step, fxType);
    return (slot >= 0) ? clamp<int>(step.fx[slot].value, 0, maxVal) : -1;
}

void cPatternEditor::matrixValidateStash()
{
    int16_t track = trackerPattern.actualTrack;
    int16_t pattern = mtProject.values.actualPattern;
    if (track == matrixStashTrack && pattern == matrixStashPattern)
        return;

    for (int i = 0; i <= Sequencer::MAXSTEP; i++)
    {
        matrixStashNote[i] = Sequencer::STEP_NOTE_EMPTY;
        matrixStashInstr[i] = 0;
    }
    matrixStashTrack = track;
    matrixStashPattern = pattern;
    matrixHeldMask = 0;
    matrixCreatedMask = 0;
    matrixHeldEdited = false;

    // P-08 (simplified): default note/instrument = step under the cursor if it has a note,
    // otherwise the last step of the track that has one, otherwise native defaults.
    Sequencer::strPattern* pat = sequencer.getPatternToUI();
    Sequencer::strPattern::strTrack* tr = &pat->track[track];
    int16_t src = -1;
    if (trackerPattern.actualStep >= 0 && trackerPattern.actualStep <= Sequencer::MAXSTEP &&
        tr->step[trackerPattern.actualStep].note >= 0)
    {
        src = trackerPattern.actualStep;
    }
    else
    {
        for (int s = tr->length; s >= 0; s--)
        {
            if (tr->step[s].note >= 0)
            {
                src = s;
                break;
            }
        }
    }

    if (src >= 0)
    {
        matrixDefaultNote = tr->step[src].note;
        matrixDefaultInstr = tr->step[src].instrument;
    }
    else
    {
        matrixDefaultNote = Sequencer::STEP_NOTE_DEFAULT;
        matrixDefaultInstr = sequencer.changeInstrumentInSpecificOrder(
          mtProject.values.lastUsedInstrument, 0, !isSampleTrack(track));
    }
}

// ---- mode list ----
// In normal mode the last used mode is preselected; in a mode, "Normal tracker" is. So the same
// double Shift + Pattern enters and leaves.
void cPatternEditor::padModeListShow()
{
    cancelPopups();

    // pads held at this moment will not get their release
    matrixHeldMask = 0;
    matrixCreatedMask = 0;
    matrixHeldEdited = false;
    melodicReleaseHeld();

    padModeListOpen = true;
    padModeListPos = (getPadMode() == kPadModeNormal) ? padModeLast : (uint8_t)kPadModeNormal;

    refreshPattern(); // leaves the right side free
    showPadModeListControl();
    lightUpPadBoard();
}

void cPatternEditor::padModeListHide()
{
    if (!padModeListOpen)
        return;
    padModeListOpen = false;
    hidePadModeListControl();
    refreshPattern();
    lightUpPadBoard();
}

void cPatternEditor::padModeListMove(int16_t value)
{
    padModeListPos = clamp<int>(padModeListPos + value, 0, kPadModeCount - 1);
    display.setControlValue(param1PopupListControl, padModeListPos);
    display.refreshControl(param1PopupListControl);
    lightUpPadBoard();
}

// Shortcuts, one pad per mode, entered at once: top row of the 4x4 zone = the modes in the order
// of the list, first pad of the second row = normal tracker. Returns -1 for another pad.
static int padModeForPad(uint8_t pad)
{
    const uint8_t row = pad / 12;
    const uint8_t col = pad % 12;
    if (col < 8)
        return -1;
    const int mode = cPatternEditor::kPadModeMatrix + (col - 8);
    if (row == 0 && mode < cPatternEditor::kPadModeCount)
        return mode;
    if (row == 1 && col == 8)
        return cPatternEditor::kPadModeNormal;
    return -1;
}

void cPatternEditor::padModeListPad(uint8_t pad, uint8_t state)
{
    const int mode = padModeForPad(pad);
    if (state != buttonPress || mode < 0)
        return;
    padModeListPos = mode;
    padModeListConfirm();
}

void cPatternEditor::padModeListLightUp()
{
    for (uint8_t pad = 0; pad < interfacePadsCount; pad++)
    {
        const int mode = padModeForPad(pad);
        if (mode >= 0)
            padsBacklight.setBackLayer(1,
                                       mode == padModeListPos ? mtConfig.values.padsLightFront
                                                              : mtConfig.values.padsLightBackDim,
                                       pad);
    }
}

void cPatternEditor::padModeListConfirm()
{
    uint8_t mode = padModeListPos;
    padModeListHide();
    if (mode == getPadMode())
        return;

    if (matrixMode)
        matrixExit();
    if (melodicMode != 0)
        melodicExit();

    if (mode == kPadModeMatrix)
        matrixEnter();
    if (mode == kPadModeGamepad)
        gamepadEnter();
    if (mode == kPadModeAlpha)
        alphaEnter();
    if (mode == kPadModeRhythm)
        rhythmEnter();

    if (mode != kPadModeNormal)
        padModeLast = mode;
}

// Arrow keys of the mode list and of the melodic modes. Returns false when the native function must run.
bool cPatternEditor::padModeArrow(uint8_t direction)
{
    if (fillState > 0 || selectedPlace >= 0)
        return false;

    if (padModeListOpen)
    {
        if (direction == moveUp || direction == moveDown)
            padModeListMove(direction == moveUp ? -1 : 1);
        return true;
    }

    if (matrixKitHeldKey() >= 0)
    {
        matrixKitSlice((direction == moveUp || direction == moveLeft) ? -1 : 1);
        return true;
    }

    if (melodicMode != 0 && mtPopups.getStepPopupState() == stepPopupNone &&
        !buttons->isButtonPressed(interfaceButtonPattern))
    {
        if (buttons->isButtonPressed(interfaceButtonShift))
            melodicShiftArrow(direction); // native selection of steps
        else
            melodicArrow(direction);
        return true;
    }

    return false;
}

void cPatternEditor::matrixEnter()
{
    cancelPopups();
    matrixMode = true;
    matrixStashTrack = -1; // force a fresh stash and default note
    matrixValidateStash();
    int16_t step = trackerPattern.actualStep;
    matrixPage = (step >= 0) ? (step / kMatrixStepsPerPage) % kMatrixPages : 0;
    matrixLastPlayheadPad = -1;
    matrixHeldMask = 0;
    matrixCreatedMask = 0;
    matrixHeldEdited = false;
    matrixLayer = kMatrixLayerTrig; // P-09: default layer = Trig
    matrixLastTouched = -1;
    matrixKitHeld = -1;
    matrixShowTitleBar();
    matrixRefreshActionButtons();
    lightUpPadBoard();
}

// T-01: Undo / Redo are bound and lit according to matrixMode, so the page follows enter / leave
void cPatternEditor::matrixRefreshActionButtons()
{
    if (fillState == 0 && !mtPopups.isNoteKeyboardPopupActive())
        refreshActualActionButtonPage();
}

// a sliced sample needs a slot for its Slice FX
static bool matrixCanWriteSound(const Sequencer::strPattern::strTrack& tr,
                                const Sequencer::strPattern::strTrack::strStep& step,
                                const cPatternEditor::RhythmSound& sound)
{
    return sound.slice < 0 ||
           matrixAllocFxSlot(tr, step, Sequencer::strFxConsts::FX_TYPE_SAMPLE_SLICE) >= 0;
}

static void functMatrixTapDrum(uint8_t state)
{
    PTE->matrixTapDrum(state);
}

// F5 in the Matrix: plays the default note of the track (P-08). It is written on the nearest step
// only with Rec on and the pattern playing.
void cPatternEditor::matrixTapDrum(uint8_t state)
{
    if (state != buttonPress)
    {
        if (state == buttonRelease)
        {
            display.setControlColors(label[4], display.getTheme().activeLabelsColors);
            display.refreshControl(label[4]);
        }
        return;
    }

    matrixValidateStash();
    const uint8_t track = trackerPattern.actualTrack;
    const uint8_t instr = matrixDefaultInstr;
    const int8_t note = matrixDefaultNote;
    const bool write = editMode == 1 || sequencer.isRec();

    // sound and position first, the screen afterwards
    gamepadAuditionStop();
    const int16_t stepIdx = sequencer.tapNote(track, note, instr, write);

    display.setControlColors(label[4], display.getTheme().inactiveLabelsColors);
    display.refreshControl(label[4]);

    if (stepIdx < 0)
    {
        gamepadInstr = instr;
        gamepadAudition(note); // stopped: only heard
        return;
    }

    auto& tr = sequencer.getPatternToUI()->track[track];
    if (!write || stepIdx > tr.length || stepIdx > Sequencer::MAXSTEP)
        return;
    auto& step = tr.step[stepIdx];
    if (step.note >= 0)
        return; // a take adds to the track

    rhythmOpenTake();
    step.note = note;
    step.instrument = instr;
    matrixStashNote[stepIdx] = Sequencer::STEP_NOTE_EMPTY;
    newFileManager.setActualPatternStructChanged();
    refreshPattern();
    matrixLightUp();
}

void cPatternEditor::matrixExit()
{
    gamepadAuditionStop();
    matrixMode = false;
    matrixKitHeld = -1;
    matrixLastPlayheadPad = -1;
    padsBacklight.clearGlobalPads(1, 1, 0);
    showTitleBarPattern();
    showActualParamOnBar(true);
    matrixRefreshActionButtons();
    lightUpPadBoard();
}

void cPatternEditor::matrixPreview(uint8_t track, uint16_t stepIdx)
{
    // same behaviour as the native setters: preview only while the transport is stopped
    if (sequencer.isPlay())
        return;
    sequencer.setSelection(stepIdx, track, stepIdx, track);
    sequencer.playSelection();
}

void cPatternEditor::matrixSetStepOn(Sequencer::strPattern::strTrack::strStep* step,
                                     uint16_t stepIdx)
{
    // restore what a pad removed, otherwise use the default note/instrument of the track.
    // A note-off step (-2..-4) is overwritten by a note in this prototype.
    if (matrixStashNote[stepIdx] >= 0)
    {
        step->note = matrixStashNote[stepIdx];
        step->instrument = matrixStashInstr[stepIdx];
        matrixStashNote[stepIdx] = Sequencer::STEP_NOTE_EMPTY;
    }
    else if (matrixOnKit())
    {
        rhythmWriteSound(*step, matrixKitSound(trackerPattern.actualTrack));
    }
    else
    {
        step->note = matrixDefaultNote;
        step->instrument = matrixDefaultInstr;
    }
}

void cPatternEditor::matrixSetStepOff(Sequencer::strPattern::strTrack::strStep* step,
                                      uint16_t stepIdx)
{
    // keep the note aside, leave fx[0], fx[1], volume, micromove, instrument untouched
    matrixStashNote[stepIdx] = step->note;
    matrixStashInstr[stepIdx] = step->instrument;
    step->note = Sequencer::STEP_NOTE_EMPTY;
}

// Step pads: press on an empty step = trig on at once (+ preview).
// Release of an active step = trig off, unless the encoder was turned while it was held.
// Held pads + encoder = change the note of every held step that has a note.
// Page pads: press = page (and Follow off); Shift + page pad = Follow on/off.
void cPatternEditor::matrixPadEvent(uint8_t pad, uint8_t state)
{
    uint8_t row = pad / kMatrixCols;
    uint8_t col = pad % kMatrixCols;
    if (row >= kMatrixRows)
        return;

    if (col >= kMatrixStepCols)
    {
        if (row == kMatrixRows - 1 && state == buttonPress)
        {
            if (buttons->isButtonPressed(interfaceButtonShift))
            {
                matrixFollow = !matrixFollow;
            }
            else
            {
                const uint8_t newPage = col - kMatrixStepCols;
                matrixFollow = false;
                if (newPage != matrixPage)
                {
                    matrixPage = newPage;
                    matrixHeldMask = 0;
                    matrixCreatedMask = 0;
                    matrixHeldEdited = false;
                }
            }
            matrixShowTitleBar();
            matrixLightUp();
        }
        else if (row < kMatrixRows - 1 && state == buttonPress)
        {
            matrixLayerPad(row, col);
        }
        return;
    }

    if (state == buttonHold)
        return;

    rhythmTakeOpen = false; // a pad edit has its own undo revision

    uint64_t bit = 1ULL << pad;

    matrixValidateStash();

    uint8_t track = trackerPattern.actualTrack;
    uint16_t stepIdx = matrixPage * kMatrixStepsPerPage + row * kMatrixStepCols + col;
    Sequencer::strPattern* pat = sequencer.getPatternToUI();
    bool inLength = stepIdx <= pat->track[track].length && stepIdx <= Sequencer::MAXSTEP;
    Sequencer::strPattern::strTrack::strStep* step = &pat->track[track].step[stepIdx];

    if (state == buttonPress)
    {
        bool fxFull = false;
        if (!inLength)
            return;

        if (matrixHeldMask == 0)
            matrixHeldEdited = false;
        matrixHeldMask |= bit;

        matrixLastTouched = stepIdx;

        if (step->note < 0 && matrixLayer == kMatrixLayerTrig && matrixOnKit() &&
            matrixStashNote[stepIdx] < 0 &&
            !matrixCanWriteSound(pat->track[track], *step, matrixKitSound(track)))
        {
            fxFull = true; // no room for the Slice FX
        }
        else if (step->note < 0 && matrixLayer == kMatrixLayerTrig)
        {
            newFileManager.storePatternUndoRevision();
            matrixSetStepOn(step, stepIdx);
            matrixCreatedMask |= bit;
            newFileManager.setActualPatternStructChanged();
            matrixPreview(track, stepIdx);
        }
        else if (step->note >= 0 && matrixLayer == kMatrixLayerRoll &&
                 buttons->isButtonPressed(interfaceButtonShift))
        {
            matrixRollToggleFlam(track, stepIdx);
        }

        trackerPattern.actualStep = stepIdx; // screen cursor follows the touched step
        refreshPattern();
        matrixShowTitleBar();
        matrixLightUp();
        if (fxFull && mtConfig.general.patternInfo == 0)
            titleBar->setRightLabel("FX full : no room for the slice");
        return;
    }

    if (state == buttonRelease)
    {
        if (!(matrixHeldMask & bit))
            return;
        matrixHeldMask &= ~bit;

        bool created = matrixCreatedMask & bit;
        matrixCreatedMask &= ~bit;

        if (matrixLayer == kMatrixLayerTrig && !created && !matrixHeldEdited && inLength &&
            step->note >= 0)
        {
            newFileManager.storePatternUndoRevision();
            matrixSetStepOff(step, stepIdx);
            newFileManager.setActualPatternStructChanged();
            refreshPattern();
        }
        else if (matrixLayer == kMatrixLayerReverse && !matrixHeldEdited && inLength &&
                 step->note >= 0)
        {
            matrixReverseToggle(track, stepIdx);
            refreshPattern();
        }

        if (matrixHeldMask == 0)
        {
            matrixHeldEdited = false;
        }
        else if (matrixLastTouched == stepIdx)
        {
            // the title bar describes a step that is still held
            uint8_t heldPad = __builtin_ctzll(matrixHeldMask);
            matrixLastTouched = matrixPage * kMatrixStepsPerPage +
                                (heldPad / kMatrixCols) * kMatrixStepCols + heldPad % kMatrixCols;
        }
        matrixShowTitleBar();
        matrixLightUp();
    }
}

// Layer pad: select a layer; tapping the active layer goes back to Trig (P-09).
// Ignored while a step pad is held, and for layers not coded yet.
void cPatternEditor::matrixLayerPad(uint8_t row, uint8_t col)
{
    uint8_t slot = row * 4 + (col - kMatrixStepCols);
    if (slot >= kMatrixLayerSlots || matrixHeldMask != 0)
        return;
    uint8_t layer = mtConfig.common.matrixLayers[slot];
    if (layer >= kMatrixLayerNone)
        return;
    matrixLayer = (layer == matrixLayer) ? kMatrixLayerTrig : layer;
    matrixLastTouched = -1;
    matrixShowTitleBar();
    matrixLightUp();
}

// D-22: left = "<pattern> | MATRIX pX [Follow]", right = "Layer : <name>"
// Held step: right = "<layer> : <value> | <other FX>", "FX full : <FX> + <FX>", or on the Trig
// layer just its FX.
void cPatternEditor::matrixShowTitleBar()
{
    if (mtConfig.general.patternInfo != 0)
        return;

    snprintf(matrixTitleLeft,
             sizeof(matrixTitleLeft),
             "%s | MATRIX p%u%s",
             cTitlePattern, // native pattern title, refreshed by showTitleBarPattern()
             matrixPage + 1,
             matrixFollow ? " Follow" : "");
    titleBar->setTitle(matrixTitleLeft);
    if (matrixKitHeldKey() >= 0)
    {
        matrixKitShowSound();
        return;
    }

    char value[24] = "";
    if (matrixLayer != kMatrixLayerTrig && matrixHeldMask != 0 && matrixLastTouched >= 0 &&
        matrixLastTouched <= Sequencer::MAXSTEP)
    {
        auto* st = &sequencer.getPatternToUI()
                      ->track[trackerPattern.actualTrack]
                      .step[matrixLastTouched];
        uint8_t rangeFxType = 0;
        int16_t rangeFxMax = 0;
        if (st->note >= 0 && matrixRangeFxSpec(matrixLayer, rangeFxType, rangeFxMax))
        {
            const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
            if (matrixAllocFxSlot(tr, *st, rangeFxType) < 0)
                snprintf(value, sizeof(value), " : FX full");
            else
            {
                int16_t v = matrixRangeFxValue(*st, rangeFxType, rangeFxMax);
                if (v < 0)
                    snprintf(value, sizeof(value), " : none");
                else
                    snprintf(value, sizeof(value), " : %d",
                             (int)(matrixLayer == kMatrixLayerSlice ? v + 1 : v));
            }
        }
        else if (st->note >= 0 && matrixLayer == kMatrixLayerReverse)
        {
            const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
            if (matrixAllocFxSlot(tr, *st, Sequencer::strFxConsts::FX_TYPE_REVERSE_PLAYBACK) < 0)
                snprintf(value, sizeof(value), " : FX full");
            else
                snprintf(value, sizeof(value), matrixReverseActive(*st) ? " : <<<" : " : none");
        }
        else if (st->note >= 0 && matrixLayer == kMatrixLayerPan)
        {
            const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
            if (matrixAllocFxSlot(tr, *st, Sequencer::strFxConsts::FX_TYPE_PANNING) < 0)
                snprintf(value, sizeof(value), " : FX full");
            else
            {
                bool hasFx = matrixFindFxSlot(*st, Sequencer::strFxConsts::FX_TYPE_PANNING) >= 0;
                matrixPanLabel(value, sizeof(value), matrixPanValue(*st), hasFx);
            }
        }
        else if (st->note >= 0 && matrixLayer == kMatrixLayerGate)
        {
            const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
            if (matrixAllocFxSlot(tr, *st, Sequencer::strFxConsts::FX_TYPE_GATE_LENGTH) < 0)
                snprintf(value, sizeof(value), " : FX full");
            else
                matrixGateLabel(value, sizeof(value), matrixGateValue(*st));
        }
        else if (st->note >= 0 && matrixLayer == kMatrixLayerRoll)
        {
            const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
            if (matrixAllocFxSlot(tr, *st, Sequencer::strFxConsts::FX_TYPE_ROLL) < 0)
                snprintf(value, sizeof(value), " : FX full");
            else
                matrixRollLabel(value, sizeof(value), matrixRollValue(*st));
        }
        else if (st->note >= 0 && matrixLayer == kMatrixLayerChance)
        {
            const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
            if (matrixAllocFxSlot(tr, *st, Sequencer::strFxConsts::FX_TYPE_CHANCE) < 0)
                snprintf(value, sizeof(value), " : FX full");
            else
                matrixChanceLabel(value, sizeof(value), matrixChanceValue(*st));
        }
        else if (st->note >= 0 && matrixLayer == kMatrixLayerMicro)
        {
            if (st->micromove >= 0)
                snprintf(value, sizeof(value), " : %d", st->micromove);
            else
                snprintf(value, sizeof(value), " : none");
        }
        else if (st->note >= 0)
        {
            if (st->volume == Sequencer::STEP_VELO_OFF)
                snprintf(value, sizeof(value), " : OFF");
            else if (st->volume >= 0)
                snprintf(value, sizeof(value), " : %d", st->volume);
            else
                snprintf(value, sizeof(value), " : %d (def)", sequencer.getInstrumentVolume(st->instrument));
        }
    }

    char fxList[32] = "";
    bool fxFull = strcmp(value, " : FX full") == 0;
    if (matrixHeldMask != 0 && matrixLastTouched >= 0 && matrixLastTouched <= Sequencer::MAXSTEP)
    {
        const auto& st = sequencer.getPatternToUI()
                           ->track[trackerPattern.actualTrack]
                           .step[matrixLastTouched];
        // the FX of the layer already shows its value: do not name it twice
        uint8_t ownType = (value[0] != 0) ? matrixLayerFxType(matrixLayer)
                                          : (uint8_t)Sequencer::strFxConsts::FX_TYPE_NONE;
        size_t prefix = 0;
        if (fxFull)
            prefix = strlen("FX full : ");
        else if (matrixLayer != kMatrixLayerTrig)
            prefix = strlen(kMatrixLayerNames[matrixLayer]) + strlen(value) + strlen(" | ");
        constexpr size_t kLabelRoom = 36; // native right label limit: 35 characters
        size_t room = (prefix + 4 < kLabelRoom) ? kLabelRoom - prefix : 4;
        matrixFxListLabel(fxList, std::min(room, sizeof(fxList)), st, ownType);
    }

    if (fxFull)
        snprintf(rightTitleBarLabel, sizeof(rightTitleBarLabel), "FX full : %s", fxList);
    else if (fxList[0] != 0 && matrixLayer == kMatrixLayerTrig)
        snprintf(rightTitleBarLabel, sizeof(rightTitleBarLabel), "%s", fxList);
    else if (fxList[0] != 0)
        snprintf(rightTitleBarLabel,
                 sizeof(rightTitleBarLabel),
                 "%s%s | %s",
                 kMatrixLayerNames[matrixLayer],
                 value,
                 fxList);
    else
        snprintf(rightTitleBarLabel,
                 sizeof(rightTitleBarLabel),
                 "Layer : %s%s",
                 kMatrixLayerNames[matrixLayer],
                 value);
    titleBar->showRightLabel(true);
    titleBar->setRightLabel(rightTitleBarLabel);
}

// Velocity layer: held trigs + encoder = relative change of step.volume (D-09).
// absent (-1) starts from the instrument volume; 0 and a negative move = OFF (-2);
// OFF and a positive move = value - 1 (same rules as the native setter, applied to all held trigs).
// Steps without a note are ignored. One Undo revision per hold gesture, only if something changes.
void cPatternEditor::matrixValueEncoder(int16_t value)
{
    uint8_t track = trackerPattern.actualTrack;
    Sequencer::strPattern::strTrack* tr = &sequencer.getPatternToUI()->track[track];

    uint16_t idx[kMatrixStepsPerPage];
    int8_t newVol[kMatrixStepsPerPage];
    uint8_t n = 0;

    for (uint8_t pad = 0; pad < kMatrixRows * kMatrixCols; pad++)
    {
        if (!(matrixHeldMask & (1ULL << pad)))
            continue;
        uint8_t row = pad / kMatrixCols;
        uint8_t col = pad % kMatrixCols;
        if (col >= kMatrixStepCols)
            continue;
        uint16_t stepIdx = matrixPage * kMatrixStepsPerPage + row * kMatrixStepCols + col;
        if (stepIdx > tr->length || stepIdx > Sequencer::MAXSTEP)
            continue;
        auto* step = &tr->step[stepIdx];
        if (step->note < 0)
            continue;

        int16_t v;
        int16_t cur;
        if (matrixLayer == kMatrixLayerMicro)
        {
            // programmed = clamp(m + value, 0, 100); 0 and a negative move = absent (-1).
            // 0 is not neutral: it delays by 1/48 step and the native code then loses Gate Length.
            cur = step->micromove;
            if (cur > 0)
                v = clamp<int>(cur + value, 0, 100);
            else
                v = (value > 0) ? clamp<int>(value, 0, 100) : -1;
        }
        else
        {
            cur = step->volume;
            v = cur;
            if (v >= 0)
            {
                if (v == 0 && value < 0)
                    v = Sequencer::STEP_VELO_OFF;
                else
                    v = clamp<int>(v + value, 0, 100);
            }
            else if (v == Sequencer::STEP_VELO_OFF)
            {
                if (value <= 0)
                    continue;
                v = clamp<int>(value - 1, 0, 100);
            }
            else
            {
                v = clamp<int>(sequencer.getInstrumentVolume(step->instrument) + value, 0, 100);
            }
        }

        if (v == cur)
            continue;
        idx[n] = stepIdx;
        newVol[n] = (int8_t)v;
        n++;
    }

    if (n == 0)
        return;

    if (!matrixHeldEdited)
        newFileManager.storePatternUndoRevision(); // one undo step per hold gesture
    matrixHeldEdited = true;

    for (uint8_t i = 0; i < n; i++)
    {
        if (matrixLayer == kMatrixLayerMicro)
            tr->step[idx[i]].micromove = newVol[i];
        else
            tr->step[idx[i]].volume = newVol[i];
    }

    newFileManager.setActualPatternStructChanged();
    matrixLastTouched = idx[n - 1];
    trackerPattern.actualStep = idx[n - 1];
    refreshPattern();
    matrixPreview(track, idx[n - 1]);
    matrixShowTitleBar();
    matrixLightUp();
}

// Chance layer: held trigs + encoder = relative change of the Chance FX of each step.
// Absent = 100 %; coming back to 100 % removes the FX and frees its slot.
// Steps without a note and steps whose two slots hold other types are skipped.
// No preview: playing the step evaluates the chance, so it would be silent at random.
void cPatternEditor::matrixChanceEncoder(int16_t value)
{
    static constexpr uint8_t kType = Sequencer::strFxConsts::FX_TYPE_CHANCE;
    Sequencer::strPattern::strTrack* tr =
      &sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
    int16_t lastStep = -1;

    for (uint8_t pad = 0; pad < kMatrixRows * kMatrixCols; pad++)
    {
        if (!(matrixHeldMask & (1ULL << pad)))
            continue;
        uint8_t row = pad / kMatrixCols;
        uint8_t col = pad % kMatrixCols;
        if (col >= kMatrixStepCols)
            continue;
        uint16_t stepIdx = matrixPage * kMatrixStepsPerPage + row * kMatrixStepCols + col;
        if (stepIdx > tr->length || stepIdx > Sequencer::MAXSTEP)
            continue;
        auto* step = &tr->step[stepIdx];
        if (step->note < 0)
            continue;

        int8_t slot = matrixAllocFxSlot(*tr, *step, kType);
        if (slot < 0)
            continue;
        int16_t cur = matrixChanceValue(*step);
        int16_t next = matrixChanceMove(cur, value);
        if (next == cur)
            continue;

        if (!matrixHeldEdited)
            newFileManager.storePatternUndoRevision(); // one undo step per hold gesture
        matrixHeldEdited = true;

        if (next == (int16_t)Sequencer::strFxConsts::CHANCE_PROB_MAX)
        {
            for (uint8_t s = 0; s < 2; s++)
            {
                if (step->fx[s].type == kType)
                {
                    step->fx[s].type = Sequencer::strFxConsts::FX_TYPE_NONE;
                    step->fx[s].value = 0;
                }
            }
        }
        else
        {
            step->fx[slot].type = kType;
            step->fx[slot].value = (uint8_t)next;
        }
        lastStep = stepIdx;
    }

    if (lastStep < 0)
        return;

    newFileManager.setActualPatternStructChanged();
    matrixLastTouched = lastStep;
    trackerPattern.actualStep = lastStep;
    refreshPattern();
    matrixShowTitleBar();
    matrixLightUp();
}

// Shift + trig in Roll layer: toggle the Flam preset (v2 = 2 hits/step, volDown).
void cPatternEditor::matrixRollToggleFlam(uint8_t track, uint16_t stepIdx)
{
    static constexpr uint8_t kType = Sequencer::strFxConsts::FX_TYPE_ROLL;
    Sequencer::strPattern::strTrack* tr = &sequencer.getPatternToUI()->track[track];
    auto* step = &tr->step[stepIdx];

    int8_t slot = matrixAllocFxSlot(*tr, *step, kType);
    if (slot < 0)
        return;

    newFileManager.storePatternUndoRevision();
    if (matrixRollValue(*step) == kMatrixRollFlamValue)
    {
        for (uint8_t s = 0; s < 2; s++)
        {
            if (step->fx[s].type == kType)
            {
                step->fx[s].type = Sequencer::strFxConsts::FX_TYPE_NONE;
                step->fx[s].value = 0;
            }
        }
    }
    else
    {
        step->fx[slot].type = kType;
        step->fx[slot].value = kMatrixRollFlamValue;
    }
    newFileManager.setActualPatternStructChanged();
    matrixPreview(track, stepIdx);
}

// Roll layer: held trigs + encoder = relative change of FX_TYPE_ROLL.
// Absent = no roll; returning below const 1 removes the FX and frees its slot.
void cPatternEditor::matrixRollEncoder(int16_t value)
{
    static constexpr uint8_t kType = Sequencer::strFxConsts::FX_TYPE_ROLL;
    uint8_t track = trackerPattern.actualTrack;
    Sequencer::strPattern::strTrack* tr = &sequencer.getPatternToUI()->track[track];
    int16_t lastStep = -1;

    for (uint8_t pad = 0; pad < kMatrixRows * kMatrixCols; pad++)
    {
        if (!(matrixHeldMask & (1ULL << pad)))
            continue;
        uint8_t row = pad / kMatrixCols;
        uint8_t col = pad % kMatrixCols;
        if (col >= kMatrixStepCols)
            continue;
        uint16_t stepIdx = matrixPage * kMatrixStepsPerPage + row * kMatrixStepCols + col;
        if (stepIdx > tr->length || stepIdx > Sequencer::MAXSTEP)
            continue;
        auto* step = &tr->step[stepIdx];
        if (step->note < 0)
            continue;

        int8_t slot = matrixAllocFxSlot(*tr, *step, kType);
        if (slot < 0)
            continue;
        int16_t cur = matrixRollValue(*step);
        int16_t next = matrixRollMove(cur, value);
        if (next == cur)
            continue;

        if (!matrixHeldEdited)
            newFileManager.storePatternUndoRevision();
        matrixHeldEdited = true;

        if (next == 0)
        {
            for (uint8_t s = 0; s < 2; s++)
            {
                if (step->fx[s].type == kType)
                {
                    step->fx[s].type = Sequencer::strFxConsts::FX_TYPE_NONE;
                    step->fx[s].value = 0;
                }
            }
        }
        else
        {
            step->fx[slot].type = kType;
            step->fx[slot].value = (uint8_t)next;
        }
        lastStep = stepIdx;
    }

    if (lastStep < 0)
        return;

    newFileManager.setActualPatternStructChanged();
    matrixLastTouched = lastStep;
    trackerPattern.actualStep = lastStep;
    refreshPattern();
    matrixPreview(track, lastStep);
    matrixShowTitleBar();
    matrixLightUp();
}

// Gate layer: held trigs + encoder = relative change of FX_TYPE_GATE_LENGTH.
// Scale: 0..100 % .. none (101). Turning past 100 % removes the FX and frees its slot.
void cPatternEditor::matrixGateEncoder(int16_t value)
{
    static constexpr uint8_t kType = Sequencer::strFxConsts::FX_TYPE_GATE_LENGTH;
    uint8_t track = trackerPattern.actualTrack;
    Sequencer::strPattern::strTrack* tr = &sequencer.getPatternToUI()->track[track];
    int16_t lastStep = -1;

    for (uint8_t pad = 0; pad < kMatrixRows * kMatrixCols; pad++)
    {
        if (!(matrixHeldMask & (1ULL << pad)))
            continue;
        uint8_t row = pad / kMatrixCols;
        uint8_t col = pad % kMatrixCols;
        if (col >= kMatrixStepCols)
            continue;
        uint16_t stepIdx = matrixPage * kMatrixStepsPerPage + row * kMatrixStepCols + col;
        if (stepIdx > tr->length || stepIdx > Sequencer::MAXSTEP)
            continue;
        auto* step = &tr->step[stepIdx];
        if (step->note < 0)
            continue;

        int8_t slot = matrixAllocFxSlot(*tr, *step, kType);
        if (slot < 0)
            continue;
        int16_t cur = matrixGateValue(*step);
        int16_t next = matrixGateMove(cur, value);
        if (next == cur)
            continue;

        if (!matrixHeldEdited)
            newFileManager.storePatternUndoRevision();
        matrixHeldEdited = true;

        if (next >= kMatrixGateAbsent)
        {
            for (uint8_t s = 0; s < 2; s++)
            {
                if (step->fx[s].type == kType)
                {
                    step->fx[s].type = Sequencer::strFxConsts::FX_TYPE_NONE;
                    step->fx[s].value = 0;
                }
            }
        }
        else
        {
            step->fx[slot].type = kType;
            step->fx[slot].value = (uint8_t)next;
        }
        lastStep = stepIdx;
    }

    if (lastStep < 0)
        return;

    newFileManager.setActualPatternStructChanged();
    matrixLastTouched = lastStep;
    trackerPattern.actualStep = lastStep;
    refreshPattern();
    matrixPreview(track, lastStep);
    matrixShowTitleBar();
    matrixLightUp();
}

// Panning layer: held trigs + encoder = relative change of FX_TYPE_PANNING (0..100, center = 50).
// Returning to 50 (0) removes the FX and frees its slot.
void cPatternEditor::matrixPanEncoder(int16_t value)
{
    static constexpr uint8_t kType = Sequencer::strFxConsts::FX_TYPE_PANNING;
    uint8_t track = trackerPattern.actualTrack;
    Sequencer::strPattern::strTrack* tr = &sequencer.getPatternToUI()->track[track];
    int16_t lastStep = -1;

    for (uint8_t pad = 0; pad < kMatrixRows * kMatrixCols; pad++)
    {
        if (!(matrixHeldMask & (1ULL << pad)))
            continue;
        uint8_t row = pad / kMatrixCols;
        uint8_t col = pad % kMatrixCols;
        if (col >= kMatrixStepCols)
            continue;
        uint16_t stepIdx = matrixPage * kMatrixStepsPerPage + row * kMatrixStepCols + col;
        if (stepIdx > tr->length || stepIdx > Sequencer::MAXSTEP)
            continue;
        auto* step = &tr->step[stepIdx];
        if (step->note < 0)
            continue;

        int8_t slot = matrixAllocFxSlot(*tr, *step, kType);
        if (slot < 0)
            continue;
        int16_t cur = matrixPanValue(*step);
        int16_t next = clamp<int>(cur + value, 0, 100);
        if (next == cur)
            continue;

        if (!matrixHeldEdited)
            newFileManager.storePatternUndoRevision();
        matrixHeldEdited = true;

        if (next == kMatrixPanCenter)
        {
            for (uint8_t s = 0; s < 2; s++)
            {
                if (step->fx[s].type == kType)
                {
                    step->fx[s].type = Sequencer::strFxConsts::FX_TYPE_NONE;
                    step->fx[s].value = 0;
                }
            }
        }
        else
        {
            step->fx[slot].type = kType;
            step->fx[slot].value = (uint8_t)next;
        }
        lastStep = stepIdx;
    }

    if (lastStep < 0)
        return;

    newFileManager.setActualPatternStructChanged();
    matrixLastTouched = lastStep;
    trackerPattern.actualStep = lastStep;
    refreshPattern();
    matrixPreview(track, lastStep);
    matrixShowTitleBar();
    matrixLightUp();
}

// Reverse layer: tap on a trig toggles <<< (1) / none (frees slot).
void cPatternEditor::matrixReverseToggle(uint8_t track, uint16_t stepIdx)
{
    static constexpr uint8_t kType = Sequencer::strFxConsts::FX_TYPE_REVERSE_PLAYBACK;
    Sequencer::strPattern::strTrack* tr = &sequencer.getPatternToUI()->track[track];
    auto* step = &tr->step[stepIdx];

    int8_t slot = matrixAllocFxSlot(*tr, *step, kType);
    if (slot < 0)
        return;

    newFileManager.storePatternUndoRevision();
    if (matrixReverseActive(*step))
    {
        for (uint8_t s = 0; s < 2; s++)
        {
            if (step->fx[s].type == kType)
            {
                step->fx[s].type = Sequencer::strFxConsts::FX_TYPE_NONE;
                step->fx[s].value = 0;
            }
        }
    }
    else
    {
        step->fx[slot].type = kType;
        step->fx[slot].value = 1;
    }
    newFileManager.setActualPatternStructChanged();
    matrixPreview(track, stepIdx);
}

// Reverse layer: held trigs + encoder (>0 = <<<, <0 = none) for multi-step editing.
void cPatternEditor::matrixReverseEncoder(int16_t value)
{
    if (value == 0)
        return;
    static constexpr uint8_t kType = Sequencer::strFxConsts::FX_TYPE_REVERSE_PLAYBACK;
    bool enable = value > 0;
    uint8_t track = trackerPattern.actualTrack;
    Sequencer::strPattern::strTrack* tr = &sequencer.getPatternToUI()->track[track];
    int16_t lastStep = -1;

    for (uint8_t pad = 0; pad < kMatrixRows * kMatrixCols; pad++)
    {
        if (!(matrixHeldMask & (1ULL << pad)))
            continue;
        uint8_t row = pad / kMatrixCols;
        uint8_t col = pad % kMatrixCols;
        if (col >= kMatrixStepCols)
            continue;
        uint16_t stepIdx = matrixPage * kMatrixStepsPerPage + row * kMatrixStepCols + col;
        if (stepIdx > tr->length || stepIdx > Sequencer::MAXSTEP)
            continue;
        auto* step = &tr->step[stepIdx];
        if (step->note < 0)
            continue;

        int8_t slot = matrixAllocFxSlot(*tr, *step, kType);
        if (slot < 0)
            continue;
        bool cur = matrixReverseActive(*step);
        if (cur == enable)
            continue;

        if (!matrixHeldEdited)
            newFileManager.storePatternUndoRevision();
        matrixHeldEdited = true;

        if (!enable)
        {
            for (uint8_t s = 0; s < 2; s++)
            {
                if (step->fx[s].type == kType)
                {
                    step->fx[s].type = Sequencer::strFxConsts::FX_TYPE_NONE;
                    step->fx[s].value = 0;
                }
            }
        }
        else
        {
            step->fx[slot].type = kType;
            step->fx[slot].value = 1;
        }
        lastStep = stepIdx;
    }

    if (lastStep < 0)
        return;

    newFileManager.setActualPatternStructChanged();
    matrixLastTouched = lastStep;
    trackerPattern.actualStep = lastStep;
    refreshPattern();
    matrixPreview(track, lastStep);
    matrixShowTitleBar();
    matrixLightUp();
}

// Simple 0..maxVal FX layers: absent (-1) .. 0 .. maxVal; returning below 0 frees the slot.
void cPatternEditor::matrixRangeFxEncoder(uint8_t fxType, int16_t maxVal, int16_t value)
{
    uint8_t track = trackerPattern.actualTrack;
    Sequencer::strPattern::strTrack* tr = &sequencer.getPatternToUI()->track[track];
    int16_t lastStep = -1;

    for (uint8_t pad = 0; pad < kMatrixRows * kMatrixCols; pad++)
    {
        if (!(matrixHeldMask & (1ULL << pad)))
            continue;
        uint8_t row = pad / kMatrixCols;
        uint8_t col = pad % kMatrixCols;
        if (col >= kMatrixStepCols)
            continue;
        uint16_t stepIdx = matrixPage * kMatrixStepsPerPage + row * kMatrixStepCols + col;
        if (stepIdx > tr->length || stepIdx > Sequencer::MAXSTEP)
            continue;
        auto* step = &tr->step[stepIdx];
        if (step->note < 0)
            continue;

        int8_t slot = matrixAllocFxSlot(*tr, *step, fxType);
        if (slot < 0)
            continue;
        const bool topDown = (fxType == Sequencer::strFxConsts::FX_TYPE_FILTER_LOWPASS);
        int16_t cur = matrixRangeFxValue(*step, fxType, maxVal);
        int16_t next;
        if (topDown)
        {
            const int16_t absent = maxVal + 1;
            const int16_t curTop = (cur < 0) ? absent : cur;
            const int16_t nextTop = clamp<int>(curTop + value, 0, absent);
            next = (nextTop >= absent) ? -1 : nextTop;
        }
        else
        {
            next = clamp<int>(cur + value, -1, maxVal);
        }
        if (next == cur)
            continue;

        if (!matrixHeldEdited)
            newFileManager.storePatternUndoRevision();
        matrixHeldEdited = true;

        if (next < 0)
        {
            for (uint8_t s = 0; s < 2; s++)
            {
                if (step->fx[s].type == fxType)
                {
                    step->fx[s].type = Sequencer::strFxConsts::FX_TYPE_NONE;
                    step->fx[s].value = 0;
                }
            }
        }
        else
        {
            step->fx[slot].type = fxType;
            step->fx[slot].value = (uint8_t)next;
        }
        lastStep = stepIdx;
    }

    if (lastStep < 0)
        return;

    newFileManager.setActualPatternStructChanged();
    matrixLastTouched = lastStep;
    trackerPattern.actualStep = lastStep;
    refreshPattern();
    matrixPreview(track, lastStep);
    matrixShowTitleBar();
    matrixLightUp();
}

void cPatternEditor::matrixEncoder(int16_t value)
{
    matrixValidateStash();
    if (matrixHeldMask == 0)
        return;
    uint8_t rangeFxType = 0;
    int16_t rangeFxMax = 0;
    if (matrixRangeFxSpec(matrixLayer, rangeFxType, rangeFxMax))
    {
        matrixRangeFxEncoder(rangeFxType, rangeFxMax, value);
        return;
    }
    if (matrixLayer == kMatrixLayerReverse)
    {
        matrixReverseEncoder(value);
        return;
    }
    if (matrixLayer == kMatrixLayerPan)
    {
        matrixPanEncoder(value);
        return;
    }
    if (matrixLayer == kMatrixLayerGate)
    {
        matrixGateEncoder(value);
        return;
    }
    if (matrixLayer == kMatrixLayerRoll)
    {
        matrixRollEncoder(value);
        return;
    }
    if (matrixLayer == kMatrixLayerChance)
    {
        matrixChanceEncoder(value);
        return;
    }
    if (matrixLayer == kMatrixLayerVelocity || matrixLayer == kMatrixLayerMicro)
    {
        matrixValueEncoder(value);
        return;
    }

    uint8_t track = trackerPattern.actualTrack;
    Sequencer::strPattern* pat = sequencer.getPatternToUI();
    Sequencer::strPattern::strTrack* tr = &pat->track[track];

    if (!matrixHeldEdited)
        newFileManager.storePatternUndoRevision(); // one undo step per hold gesture
    matrixHeldEdited = true;

    int16_t lastStep = -1;
    for (uint8_t pad = 0; pad < kMatrixRows * kMatrixCols; pad++)
    {
        if (!(matrixHeldMask & (1ULL << pad)))
            continue;
        uint8_t row = pad / kMatrixCols;
        uint8_t col = pad % kMatrixCols;
        uint16_t stepIdx = matrixPage * kMatrixStepsPerPage + row * kMatrixStepCols + col;
        if (stepIdx > tr->length || stepIdx > Sequencer::MAXSTEP)
            continue;
        Sequencer::strPattern::strTrack::strStep* step = &tr->step[stepIdx];
        if (step->note < 0)
            continue;

        int16_t note = step->note + value;
        if (note < 0)
            note = 0;
        if (note > Sequencer::STEP_NOTE_MAX)
            note = Sequencer::STEP_NOTE_MAX;
        step->note = note;
        matrixStashNote[stepIdx] = Sequencer::STEP_NOTE_EMPTY;

        // P-08: the last edited note/instrument becomes the default of the track
        matrixDefaultNote = step->note;
        matrixDefaultInstr = step->instrument;
        lastStep = stepIdx;
    }

    if (lastStep < 0)
        return;

    newFileManager.setActualPatternStructChanged();
    trackerPattern.actualStep = lastStep;
    refreshPattern();
    matrixPreview(track, lastStep);
}

void cPatternEditor::matrixLightUp()
{
    if (padModeListOpen)
        return; // the pads show the mode list

    padsBacklight.clearGlobalPads(1, 1, 0);

    uint8_t track = trackerPattern.actualTrack;
    Sequencer::strPattern* pat = sequencer.getPatternToUI();
    Sequencer::strPattern::strTrack* tr = &pat->track[track];

    int16_t playStep = -1;
    if (!sequencer.isStop())
    {
        playStep = sequencer.ptrPlayer->track[track].actual_pos;
    }
    matrixLastPlayStep = playStep;
    matrixLastPlayheadPad = -1;

    // Follow: the page jumps to the playhead (held pads freeze the page)
    if (matrixFollow && playStep >= 0 && matrixHeldMask == 0)
    {
        uint8_t newPage = (playStep / kMatrixStepsPerPage) % kMatrixPages;
        if (newPage != matrixPage)
        {
            matrixPage = newPage;
            matrixShowTitleBar();
        }
    }

    for (uint8_t row = 0; row < kMatrixRows; row++)
    {
        for (uint8_t col = 0; col < kMatrixStepCols; col++)
        {
            uint8_t pad = row * kMatrixCols + col;
            uint16_t stepIdx = matrixPage * kMatrixStepsPerPage + row * kMatrixStepCols + col;
            if (stepIdx > tr->length)
                continue; // outside length: dark

            bool isTrig = tr->step[stepIdx].note >= 0;
            bool isPlayhead = (playStep == (int16_t)stepIdx);

            if (isPlayhead)
            {
                // playhead = inverted pad: a trig goes dark, an empty step lights up.
                // (native blink is 500 ms, too slow for a moving playhead)
                matrixLastPlayheadPad = pad;
                if (!isTrig)
                    padsBacklight.setBackLayer(1, mtConfig.values.padsLightFront, pad);
                continue;
            }

            if (isTrig)
            {
                uint8_t level = mtConfig.values.padsLightFront; // trig
                if (matrixLayer == kMatrixLayerVelocity)
                {
                    // brightness follows the velocity: absent = instrument volume, OFF = very dim
                    int16_t vol = tr->step[stepIdx].volume;
                    if (vol == Sequencer::STEP_VELO_OFF)
                        level = 2;
                    else
                    {
                        if (vol < 0)
                            vol = sequencer.getInstrumentVolume(tr->step[stepIdx].instrument);
                        level = 4 + (vol * (mtConfig.values.padsLightFront - 4)) / 100;
                    }
                }
                if (matrixLayer == kMatrixLayerChance)
                {
                    // brightness follows the probability (absent = 100 %); conditions = mid level
                    int16_t c = matrixChanceValue(tr->step[stepIdx]);
                    int range = mtConfig.values.padsLightFront - 2;
                    if (c > (int16_t)Sequencer::strFxConsts::CHANCE_PROB_MAX)
                        c = 50;
                    level = 2 + (c * range) / 100;
                }
                if (matrixLayer == kMatrixLayerMicro)
                {
                    // brightness follows the delay: absent / 0 = on the grid = dimmest
                    int16_t m = tr->step[stepIdx].micromove;
                    level = 4 + ((m < 0 ? 0 : m) * (mtConfig.values.padsLightFront - 4)) / 100;
                }
                if (matrixLayer == kMatrixLayerRoll)
                {
                    // brightness follows roll density: absent = dim (4), 1..16 = 6..front
                    int16_t r = matrixRollValue(tr->step[stepIdx]);
                    int16_t period = r % kMatrixRollStride;
                    if (period == 0)
                        level = 4;
                    else
                    {
                        int range = std::max<int>(0, (int)mtConfig.values.padsLightFront - 6);
                        level = 6 + ((period - 1) * range) / (Sequencer::strFxConsts::ROLL_PERIOD_MAX - 1);
                    }
                }
                if (matrixLayer == kMatrixLayerGate)
                {
                    // brightness follows gate length: 0 % = dim (2), absent (101) = full front
                    int16_t g = matrixGateValue(tr->step[stepIdx]);
                    int range = std::max<int>(0, (int)mtConfig.values.padsLightFront - 2);
                    level = 2 + (g * range) / kMatrixGateAbsent;
                }
                if (matrixLayer == kMatrixLayerPan)
                {
                    // brightness follows pan distance from center: 0 = dim (4), +-50 = full front
                    int16_t dist = std::abs(matrixPanValue(tr->step[stepIdx]) - kMatrixPanCenter);
                    int range = std::max<int>(0, (int)mtConfig.values.padsLightFront - 4);
                    level = 4 + (dist * range) / kMatrixPanCenter;
                }
                if (matrixLayer == kMatrixLayerReverse)
                {
                    level = matrixReverseActive(tr->step[stepIdx]) ? mtConfig.values.padsLightFront : 4;
                }
                {
                    uint8_t rType = 0;
                    int16_t rMax = 0;
                    if (matrixRangeFxSpec(matrixLayer, rType, rMax))
                    {
                        int16_t v = matrixRangeFxValue(tr->step[stepIdx], rType, rMax);
                        int range = std::max<int>(0, (int)mtConfig.values.padsLightFront - 4);
                        level = 4 + ((v < 0 ? 0 : v) * range) / rMax;
                    }
                }
                padsBacklight.setBackLayer(1, level, pad);
            }
            else if (tr->step[stepIdx].hasAnyFx())
            {
                padsBacklight.setBackLayer(1, mtConfig.values.padsLightBackDim, pad); // P-Lock only
            }
        }
    }

    // page pads: bottom row, columns 8-11
    for (uint8_t p = 0; p < kMatrixPages; p++)
    {
        uint8_t pad = (kMatrixRows - 1) * kMatrixCols + kMatrixStepCols + p;
        bool pageExists = (p * kMatrixStepsPerPage) <= tr->length;
        if (p == matrixPage)
            padsBacklight.setBackLayer(1, mtConfig.values.padsLightFront, pad);
        else if (pageExists)
            padsBacklight.setBackLayer(1, mtConfig.values.padsLightBackDim, pad);
    }

    // layer pads (rows 0-2, columns 8-11): available = dim, selected = strong.
    // Follow is shown in the title bar (D-22), no longer on a pad.
    for (uint8_t slot = 0; slot < kMatrixLayerSlots; slot++)
    {
        uint8_t layer = mtConfig.common.matrixLayers[slot];
        if (layer >= kMatrixLayerNone)
            continue;
        padsBacklight.setBackLayer(1,
                                   (layer == matrixLayer) ? mtConfig.values.padsLightFront
                                                          : mtConfig.values.padsLightBackDim,
                                   matrixLayerPadIndex(slot));
    }
}

// ##############################################################################################
// ###############################              GAMEPAD             #############################
// ##############################################################################################
// Columns 0-7 = grid: one column = one step, one row = one semitone, high notes at the top. It is
// dark except for the notes and the cursor, and follows the cursor (8 steps, 4 semitones).
// Columns 8-11 = directional cross, octaves and nine chords. A chord is the native MIDI Chord FX,
// so it works on synth and MIDI instruments only.

enum GamepadFunction : uint8_t
{
    gpChord = 0, // + chord index of chordDef[]
    gpUp = 100,
    gpDown,
    gpLeft,
    gpRight,
    gpCenter,
    gpOctaveUp,
    gpOctaveDown
};

static constexpr uint8_t kGamepadFunctions[kMatrixRows][4] = {
    { gpChord + 5, gpUp, gpChord + 4, gpChord + 1 },          // major, up, minor, sus2
    { gpLeft, gpCenter, gpRight, gpChord + 7 },               // sus4
    { gpChord + 23, gpDown, gpChord + 20, gpChord + 24 },     // 7, down, minor 7, major 7
    { gpOctaveDown, gpOctaveUp, gpChord + 3, gpChord + 6 },   // octaves, diminished, augmented
};

static const char* gamepadChordName(uint8_t chord)
{
    switch (chord)
    {
        case 1: return "sus2";
        case 3: return "dim";
        case 4: return "min";
        case 5: return "maj";
        case 6: return "aug";
        case 7: return "sus4";
        case 20: return "min7";
        case 23: return "7";
        case 24: return "maj7";
        default: break;
    }
    if (chord > MAX_CHORD)
        return "?";
    const char* name = chordDefName[chord]; // native name, the three-note ones start with a space
    return (name[0] == ' ') ? name + 1 : name;
}

static bool gamepadInstrPlaysChords(uint8_t instr)
{
    return isSynthInstrument(instr) || isMidiInstrument(instr);
}

// removes a note and its chord (its slice, too, in Rhythm First), keeps the rest of the step
static void melodicClearNote(Sequencer::strPattern::strTrack::strStep& step)
{
    step.note = Sequencer::STEP_NOTE_EMPTY;
    int8_t slot = matrixFindFxSlot(step, Sequencer::strFxConsts::FX_TYPE_MIDI_CHORD);
    if (slot >= 0)
    {
        step.fx[slot].type = Sequencer::strFxConsts::FX_TYPE_NONE;
        step.fx[slot].value = 0;
    }
    slot = matrixFindFxSlot(step, Sequencer::strFxConsts::FX_TYPE_SAMPLE_SLICE);
    if (slot >= 0 && PTE->melodicMode == cPatternEditor::kPadModeRhythm)
        step.fx[slot] = { 0, 0 };
}

// chord of a step, 0 = none
static uint8_t gamepadStepChord(const Sequencer::strPattern::strTrack::strStep& step)
{
    int8_t slot = matrixFindFxSlot(step, Sequencer::strFxConsts::FX_TYPE_MIDI_CHORD);
    return (slot >= 0) ? step.fx[slot].value : 0;
}

// does this step play this pitch? A chord plays several, as sendMidiChordOn() sends them.
static bool gamepadStepPlays(const Sequencer::strPattern::strTrack::strStep& step, int note)
{
    if (step.note < 0 || note < step.note)
        return false;
    if (note == step.note)
        return true;
    const uint8_t chord = gamepadInstrPlaysChords(step.instrument) ? gamepadStepChord(step) : 0;
    const int interval = note - step.note;
    return chord > 0 && chord <= MAX_CHORD && interval < CHORD_FOR_MAX &&
           (chordDef[chord] & (1 << interval)) != 0;
}

void cPatternEditor::gamepadEnter()
{
    cancelPopups();

    // same default note and instrument as the Matrix (P-08)
    matrixStashTrack = -1;
    matrixValidateStash();
    gamepadNote = matrixDefaultNote;
    gamepadInstr = matrixDefaultInstr;

    melodicMode = kPadModeGamepad;
    gamepadHeldChordPad = -1;
    gamepadLastPlayStep = -1;
    gamepadMessage = kGamepadNoMessage;

    matrixRefreshActionButtons();
    gamepadViewLow = clamp<int>(gamepadNote - 1, 0, Sequencer::STEP_NOTE_MAX - (kMatrixRows - 1));
    gamepadSnapToNote();
    gamepadGoTo(trackerPattern.actualStep);
}

void cPatternEditor::melodicExit()
{
    gamepadAuditionStop();
    melodicMode = 0;
    melodicReleaseHeld();
    padsBacklight.clearGlobalPads(1, 1, 0);
    showTitleBarPattern();
    showActualParamOnBar(true);
    matrixRefreshActionButtons();
    lightUpPadBoard();
}

uint8_t cPatternEditor::gamepadInstrForTrack()
{
    return sequencer.changeInstrumentInSpecificOrder(
      gamepadInstr, 0, !isSampleTrack(trackerPattern.actualTrack));
}

void cPatternEditor::gamepadGoTo(int16_t stepIdx)
{
    const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
    trackerPattern.actualStep =
      clamp<int>(stepIdx, 0, std::min<int>(tr.length, Sequencer::MAXSTEP));
    trackerPattern.selectState = 1;
    trackerPattern.selectColumn = 0;
    isSelectingNow = 0;

    gamepadMessage = kGamepadNoMessage;

    focusOnActual();
    refreshPattern();
    melodicShowTitleBar();
    melodicLightUp();
}

void cPatternEditor::gamepadMove(int8_t delta)
{
    const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
    const int last = std::min<int>(tr.length, Sequencer::MAXSTEP);
    int next = trackerPattern.actualStep + delta;
    gamepadGoTo(next < 0 ? last : (next > last ? 0 : next)); // loops at both ends
}

// Puts the cursor on the note of its step, when the mode opens and after an undo
void cPatternEditor::gamepadSnapToNote()
{
    const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
    const int8_t note = tr.step[clamp<int>(trackerPattern.actualStep, 0, Sequencer::MAXSTEP)].note;
    if (note >= 0)
        gamepadNote = note;
    gamepadScrollToCursor();
}

// smallest scroll that brings the pitch of the cursor into the four rows
void cPatternEditor::gamepadScrollToCursor()
{
    int low = gamepadViewLow;
    if (gamepadNote < low)
        low = gamepadNote;
    if (gamepadNote > low + kMatrixRows - 1)
        low = gamepadNote - (kMatrixRows - 1);
    gamepadViewLow = clamp<int>(low, 0, Sequencer::STEP_NOTE_MAX - (kMatrixRows - 1));
}

// true when the cell of the cursor (step and pitch) is lit: the note of the step, or a note of its
// chord
bool cPatternEditor::gamepadOnNote()
{
    const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
    return gamepadStepPlays(tr.step[clamp<int>(trackerPattern.actualStep, 0, Sequencer::MAXSTEP)],
                            gamepadNote);
}

// the pattern changed under the cursor (edit, undo, redo)
void cPatternEditor::gamepadAfterEdit()
{
    gamepadGoTo(trackerPattern.actualStep);
}

// Moves the cursor up or down in the grid. The notes stay where they are: to move one, place it
// again at another height.
void cPatternEditor::gamepadPitch(int8_t delta)
{
    const int note = gamepadNote + delta;
    if (note < 0 || note > Sequencer::STEP_NOTE_MAX)
        return;

    gamepadMessage = kGamepadNoMessage;
    gamepadNote = note;
    gamepadScrollToCursor();
    gamepadShowTitleBar();
    gamepadLightUp();
    gamepadAudition(gamepadNote);
}

// Center of the cross, or second tap on the pad of the cursor. Lit cell: removes the note, with its
// chord. Dark cell: places a note. A step holds one note or one chord: if it already has one at
// another height, it moves to the cursor.
void cPatternEditor::gamepadToggleNote()
{
    const uint8_t track = trackerPattern.actualTrack;
    const int16_t stepIdx = trackerPattern.actualStep;
    auto& step = sequencer.getPatternToUI()->track[track].step[stepIdx];

    newFileManager.storePatternUndoRevision();

    const bool place = !gamepadOnNote();
    if (place)
    {
        if (step.note < 0)
            step.instrument = gamepadInstrForTrack();
        step.note = gamepadNote;
    }
    else
    {
        // the chord goes with its note; the other FX, volume and microtiming stay (D-13)
        melodicClearNote(step);
    }
    newFileManager.setActualPatternStructChanged();
    gamepadAfterEdit();

    if (place)
        gamepadPreview(track, stepIdx);
}

// Puts a chord on the step of the cursor. On a lit cell the root of the step stays, only the chord
// changes; on a dark cell the root is the pitch of the cursor.
void cPatternEditor::gamepadSetChord(uint8_t chord, bool newRevision)
{
    static constexpr uint8_t kType = Sequencer::strFxConsts::FX_TYPE_MIDI_CHORD;
    const uint8_t track = trackerPattern.actualTrack;
    const int16_t stepIdx = trackerPattern.actualStep;
    auto& tr = sequencer.getPatternToUI()->track[track];
    auto& step = tr.step[stepIdx];

    const bool onNote = step.note >= 0;
    const uint8_t instr = onNote ? step.instrument : gamepadInstrForTrack();
    const int8_t slot = matrixAllocFxSlot(tr, step, kType);

    if (!gamepadInstrPlaysChords(instr) || slot < 0)
    {
        // nothing is written
        gamepadMessage = (slot < 0) ? kGamepadFxFull : kGamepadNoChord;
        gamepadShowTitleBar();
        return;
    }

    if (newRevision)
        newFileManager.storePatternUndoRevision();

    if (newRevision && !gamepadOnNote())
        step.note = gamepadNote;
    step.instrument = instr;
    step.fx[slot].type = kType;
    step.fx[slot].value = chord;
    newFileManager.setActualPatternStructChanged();
    gamepadAfterEdit();
    gamepadPreview(track, stepIdx);
}

// Jog wheel: one notch = one step, without acceleration. Chord pad held: one notch = one chord.
void cPatternEditor::gamepadEncoder(int16_t value)
{
    if (value == 0)
        return;
    const int8_t dir = value > 0 ? 1 : -1;

    if (gamepadHeldChordPad < 0)
    {
        gamepadMove(dir);
        return;
    }

    const auto& step = sequencer.getPatternToUI()
                         ->track[trackerPattern.actualTrack]
                         .step[trackerPattern.actualStep];
    if (gamepadStepChord(step) == 0)
        return; // the pad was refused

    int chord = gamepadHeldChord + dir;
    gamepadHeldChord = (chord < 1) ? MAX_CHORD : (chord > MAX_CHORD ? 1 : chord);
    gamepadSetChord(gamepadHeldChord, false); // one undo revision per hold
}

void cPatternEditor::gamepadPadEvent(uint8_t pad, uint8_t state)
{
    const uint8_t row = pad / kMatrixCols;
    const uint8_t col = pad % kMatrixCols;
    if (row >= kMatrixRows)
        return;

    if (state == buttonRelease)
    {
        if (pad == gamepadHeldChordPad)
            gamepadHeldChordPad = -1;
        return;
    }
    if (state != buttonPress)
        return;

    if (col < kMatrixStepCols)
    {
        const int16_t stepIdx =
          (trackerPattern.actualStep / kMatrixStepCols) * kMatrixStepCols + col;
        const int8_t note = gamepadViewLow + (kMatrixRows - 1 - row);
        const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
        if (stepIdx > tr.length || stepIdx > Sequencer::MAXSTEP)
            return;
        if (stepIdx == trackerPattern.actualStep && note == gamepadNote)
        {
            gamepadToggleNote();
            return;
        }
        gamepadNote = note;
        gamepadGoTo(stepIdx);
        gamepadAudition(note);
        return;
    }

    const uint8_t function = kGamepadFunctions[row][col - kMatrixStepCols];
    switch (function)
    {
        case gpUp: gamepadPitch(1); break;
        case gpDown: gamepadPitch(-1); break;
        case gpOctaveUp: gamepadPitch(12); break;
        case gpOctaveDown: gamepadPitch(-12); break;
        case gpLeft: gamepadMove(-1); break;
        case gpRight: gamepadMove(1); break;
        case gpCenter: gamepadToggleNote(); break;
        default:
            gamepadHeldChordPad = pad;
            gamepadHeldChord = function - gpChord;
            gamepadSetChord(gamepadHeldChord, true);
            break;
    }
}

// Previews only sound while the transport is stopped. A preview still playing is cut, so that a
// fast move is heard note by note. Returns false when the pattern or a loop is playing.
bool cPatternEditor::gamepadStopPreview()
{
    gamepadAuditionStop();
    if (sequencer.isStop())
        return true;
    if (!sequencer.isPlayingSelection() || sequencer.isPlayingSelectionLooped())
        return false;
    sequencer.stop();
    return true;
}

void cPatternEditor::gamepadPreview(uint8_t track, uint16_t stepIdx)
{
    if (gamepadStopPreview())
        matrixPreview(track, stepIdx);
}

// Plays the next note to place, without writing it
void cPatternEditor::gamepadAudition(int8_t note)
{
    if (gamepadStopPreview())
        padNoteOn(note, false);
}

// Native manual note on the selected track. During playback it behaves like the pads of the
// native green mode.
void cPatternEditor::padNoteOn(int8_t note, bool hold)
{
    gamepadStopPreview();

    const uint8_t track = trackerPattern.actualTrack;
    const uint8_t stepIdx = trackerPattern.actualStep;
    sequencer.setSelection(stepIdx, track, stepIdx, track);

    // the native manual note plays the last used instrument, and would write the step with Rec on
    const auto savedInstrument = mtProject.values.lastUsedInstrument;
    const uint8_t savedEditMode = editMode;
    mtProject.values.lastUsedInstrument = gamepadInstrForTrack();
    editMode = 0;
    sequencer.handleNoteOn(Sequencer::GRID_PREVIEW_ONLY, note, -1, 0);
    editMode = savedEditMode;
    mtProject.values.lastUsedInstrument = savedInstrument;

    gamepadAuditionOn = true;
    gamepadAuditionHold = hold;
    gamepadAuditionTimer = 0;
}

void cPatternEditor::gamepadAuditionStop()
{
    if (!gamepadAuditionOn)
        return;
    gamepadAuditionOn = false;
    sequencer.stopManualNotes();
}

// left = "GAMEPAD | Track 3". Right, on the note of the step: "Step 5/32 : C4 maj7"; elsewhere the
// pitch of the cursor in brackets, then what the step holds: "Step 5/32 : (E4) C4 maj7"
void cPatternEditor::gamepadShowTitleBar()
{
    if (mtConfig.general.patternInfo != 0)
        return;

    snprintf(matrixTitleLeft,
             sizeof(matrixTitleLeft),
             "GAMEPAD | Track %d",
             trackerPattern.actualTrack + 1);
    titleBar->setTitle(matrixTitleLeft);

    const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
    const auto& step = tr.step[clamp<int>(trackerPattern.actualStep, 0, Sequencer::MAXSTEP)];

    if (gamepadMessage == kGamepadFxFull)
    {
        char fxList[26];
        matrixFxListLabel(fxList, sizeof(fxList), step, Sequencer::strFxConsts::FX_TYPE_NONE);
        snprintf(rightTitleBarLabel, sizeof(rightTitleBarLabel), "FX full : %s", fxList);
    }
    else if (gamepadMessage == kGamepadNoChord)
    {
        snprintf(rightTitleBarLabel, sizeof(rightTitleBarLabel), "Chords : synth or MIDI only");
    }
    else
    {
        const bool onNote = step.note >= 0;
        char cursorNote[10] = "";
        if (step.note != gamepadNote)
            snprintf(cursorNote, sizeof(cursorNote), "(%s) ", mtNotes[gamepadNote]);
        const uint8_t chord =
          (onNote && gamepadInstrPlaysChords(step.instrument)) ? gamepadStepChord(step) : 0;
        snprintf(rightTitleBarLabel,
                 sizeof(rightTitleBarLabel),
                 "Step %d/%d : %s%s %s",
                 trackerPattern.actualStep + 1,
                 tr.length + 1,
                 cursorNote,
                 onNote ? mtNotes[step.note] : "",
                 chord > 0 ? gamepadChordName(chord) : "");
    }
    titleBar->showRightLabel(true);
    titleBar->setRightLabel(rightTitleBarLabel);
}

void cPatternEditor::gamepadLightUp()
{
    padsBacklight.clearGlobalPads(1, 1, 0);

    const uint8_t front = mtConfig.values.padsLightFront;
    const uint8_t mid = mtConfig.values.padsLightBack;
    const uint8_t dim = mtConfig.values.padsLightBackDim;

    const uint8_t track = trackerPattern.actualTrack;
    const auto& tr = sequencer.getPatternToUI()->track[track];
    const int16_t cursor = clamp<int>(trackerPattern.actualStep, 0, Sequencer::MAXSTEP);
    const int16_t firstStep = (cursor / kMatrixStepCols) * kMatrixStepCols;

    const int16_t playStep =
      sequencer.isStop() ? -1 : (int16_t)sequencer.ptrPlayer->track[track].actual_pos;
    gamepadLastPlayStep = playStep;

    // Grid: dark at rest. Every pitch heard is lit, so a chord lights several pads of its column.
    // Note = strong (dark while the playhead is on it), cursor = dim on an empty cell, mid level
    // on a note.
    for (uint8_t col = 0; col < kMatrixStepCols; col++)
    {
        const int16_t stepIdx = firstStep + col;
        if (stepIdx > tr.length || stepIdx > Sequencer::MAXSTEP)
            break;
        for (uint8_t row = 0; row < kMatrixRows; row++)
        {
            const int note = gamepadViewLow + (kMatrixRows - 1 - row);
            const bool isNote = gamepadStepPlays(tr.step[stepIdx], note);
            uint8_t level = 0;
            if (stepIdx == cursor && note == gamepadNote)
                level = isNote ? mid : dim;
            else if (isNote && stepIdx != playStep)
                level = front;
            if (level > 0)
                padsBacklight.setBackLayer(1, level, row * kMatrixCols + col);
        }
    }

    const auto& step = tr.step[cursor];
    const bool chords =
      gamepadInstrPlaysChords(step.note >= 0 ? step.instrument : gamepadInstrForTrack());
    const uint8_t stepChord = gamepadOnNote() ? gamepadStepChord(step) : 0;

    // The four directions stand out; everything else on this side stays below them.
    for (uint8_t row = 0; row < kMatrixRows; row++)
    {
        for (uint8_t i = 0; i < 4; i++)
        {
            const uint8_t function = kGamepadFunctions[row][i];
            uint8_t level = dim;
            if (function == gpUp || function == gpDown || function == gpLeft || function == gpRight)
                level = front;
            else if (function == gpCenter)
                level = mid;
            else if (function < gpUp)
                level = !chords ? 0 : (stepChord == function - gpChord ? mid : dim);
            if (level > 0)
                padsBacklight.setBackLayer(1, level, row * kMatrixCols + kMatrixStepCols + i);
        }
    }
}

// ##############################################################################################
// ###############################   MELODIC MODES : COMMON PART    #############################
// ##############################################################################################

void cPatternEditor::melodicPadEvent(uint8_t pad, uint8_t state)
{
    if (pad / kMatrixCols >= kMatrixRows || state == buttonHold)
        return;
    switch (melodicMode)
    {
        case kPadModeGamepad: gamepadPadEvent(pad, state); break;
        case kPadModeAlpha: alphaPadEvent(pad, state); break;
        case kPadModeRhythm: rhythmPadEvent(pad, state); break;
        default: break;
    }
}

void cPatternEditor::melodicEncoder(int16_t value)
{
    switch (melodicMode)
    {
        case kPadModeGamepad: gamepadEncoder(value); break;
        case kPadModeAlpha:
        case kPadModeRhythm:
            if (value == 0)
                break;
            if (melodicMode == kPadModeRhythm && rhythmHeldTap >= 0 && rhythmHeldTapKey() < 0)
            {
                rhythmHeldTap = -1;
                rhythmHeldStep = -1;
            }
            if (melodicMode == kPadModeRhythm && rhythmHeldTapKey() >= 0 && !rhythmNotesFirst)
                rhythmTapJog(value > 0 ? 1 : -1);
            else
                melodicStepMove(value > 0 ? 1 : -1);
            break;
        default: break;
    }
}

void cPatternEditor::melodicArrow(uint8_t direction)
{
    if (melodicMode == kPadModeGamepad)
    {
        switch (direction)
        {
            case moveLeft: gamepadMove(-1); break;
            case moveRight: gamepadMove(1); break;
            case moveUp: gamepadPitch(1); break;
            case moveDown: gamepadPitch(-1); break;
            default: break;
        }
        return;
    }

    if (melodicMode == kPadModeRhythm && rhythmHeldTap >= 0 && rhythmHeldTapKey() < 0)
    {
        rhythmHeldTap = -1;
        rhythmHeldStep = -1;
    }
    if (melodicMode == kPadModeRhythm && rhythmHeldTapKey() >= 0 && !rhythmNotesFirst)
    {
        rhythmTapInstrument((direction == moveUp || direction == moveLeft) ? -1 : 1);
        return;
    }

    // Up / Down follow the screen, as in the normal tracker. Left / Right do the same, because
    // these modes stay on one track.
    melodicStepMove((direction == moveUp || direction == moveLeft) ? -1 : 1);
}

void cPatternEditor::melodicStepMove(int8_t delta)
{
    if (melodicMode == kPadModeRhythm)
    {
        if (rhythmPitchPass)
        {
            rhythmSelectNote(delta); // from note to note
            return;
        }
        gamepadMove(delta);
        rhythmPage = (trackerPattern.actualStep / kMatrixStepsPerPage) % kMatrixPages;
        melodicShowTitleBar();
        melodicLightUp();
        return;
    }
    gamepadMove(delta);
}

// Shift + arrow selects steps as in the normal tracker, Shift + Up on the first step selects the
// whole track. The selection never leaves the track of the mode.
void cPatternEditor::melodicShiftArrow(uint8_t direction)
{
    if (mtConfig.general.patternArrangement >= kPatternArrangementCount)
        return;
    switch (arrangementDirection[mtConfig.general.patternArrangement][direction])
    {
        case moveUp: previousStep(); break;
        case moveDown: nextStep(); break;
        default: return;
    }
    trackerPattern.selectStartTrack = trackerPattern.actualTrack;
    trackerPattern.selectEndTrack = trackerPattern.actualTrack;
    refreshPattern();
    melodicShowTitleBar();
}

// Delete: the notes go with their chords, then the selection is dropped
void cPatternEditor::melodicAfterDelete()
{
    auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
    for (int s = sequencer.selection.firstStep; s <= sequencer.selection.lastStep; s++)
    {
        if (s <= Sequencer::MAXSTEP && tr.step[s].note == Sequencer::STEP_NOTE_EMPTY)
            melodicClearNote(tr.step[s]);
    }
    const int16_t cursor = trackerPattern.actualStep;
    const int8_t note = gamepadNote;
    melodicAfterUndo();
    gamepadNote = note;
    trackerPattern.actualStep = cursor;
    melodicShowTitleBar();
    melodicLightUp();
}

void cPatternEditor::melodicLightUp()
{
    if (padModeListOpen)
        return; // the pads show the mode list

    switch (melodicMode)
    {
        case kPadModeGamepad: gamepadLightUp(); break;
        case kPadModeAlpha: alphaLightUp(); break;
        case kPadModeRhythm: rhythmLightUp(); break;
        default: break;
    }
}

void cPatternEditor::melodicShowTitleBar()
{
    switch (melodicMode)
    {
        case kPadModeGamepad: gamepadShowTitleBar(); break;
        case kPadModeAlpha: alphaShowTitleBar(); break;
        case kPadModeRhythm: rhythmShowTitleBar(); break;
        default: break;
    }
}

// native Undo / Redo: the pattern and the cursor were restored
void cPatternEditor::melodicAfterUndo()
{
    alphaHistoryCount = 0; // its entries no longer match the pattern
    rhythmTakeOpen = false;
    rhythmPitchOpen = false;
    if (melodicMode == kPadModeGamepad)
        gamepadSnapToNote();
    gamepadGoTo(trackerPattern.actualStep);
}

// forgets the held pads, when their release will not reach the mode
void cPatternEditor::melodicReleaseHeld()
{
    gamepadHeldChordPad = -1;
    alphaHeldGap = 0;
    rhythmErasing = false;
    rhythmHeldTap = -1;
    rhythmHeldStep = -1;
    if (keyboardHeldPad >= 0)
        keyboardNoteOff(keyboardHeldPad);
}

// the octave of the current note ends up on the second octave of the keyboard
void cPatternEditor::keyboardInitBase()
{
    keyboardBase = clamp<int>((gamepadNote / 12 - 1) * 12, 0, 96);
}

void cPatternEditor::keyboardOctave(int8_t direction)
{
    keyboardBase = clamp<int>(keyboardBase + 12 * direction, 0, 96);
}

void cPatternEditor::keyboardNoteOn(uint8_t pad, int8_t note)
{
    keyboardHeldPad = pad;
    keyboardHeldNote = note;
    padNoteOn(note, true);
}

void cPatternEditor::keyboardNoteOff(uint8_t pad)
{
    if (pad != keyboardHeldPad)
        return;
    keyboardHeldPad = -1;
    keyboardHeldNote = -1;
    gamepadAuditionStop();
}

// C = mid level, other white keys = dim, black keys = dark, strongNote = strong
void cPatternEditor::keyboardLightKey(uint8_t pad, int note, int strongNote)
{
    static constexpr uint16_t kWhiteKeys = 0b101010110101; // bit 0 = C
    if (note < 0 || note > Sequencer::STEP_NOTE_MAX)
        return;
    uint8_t level = 0;
    if (note == strongNote)
        level = mtConfig.values.padsLightFront;
    else if (note % 12 == 0)
        level = mtConfig.values.padsLightBack;
    else if (kWhiteKeys & (1 << (note % 12)))
        level = mtConfig.values.padsLightBackDim;
    if (level > 0)
        padsBacklight.setBackLayer(1, level, pad);
}

// ##############################################################################################
// ###############################           ALPHANUMERIC           #############################
// ##############################################################################################
// Columns 0-2, rows 0-2 = gaps of 1 to 9 steps. Row 3 = octave -, back, octave +.
// Normal keyboard = columns 3-11. Zigzag keyboard = columns 5-11, from the right.
// Tap a gap = writes the last note heard, then moves. Hold a gap = every note played is written.

static constexpr uint8_t kAlphaGapCols = 3;

static void functAlphaKeyboard()
{
    PTE->alphaToggleKeyboard();
}

void cPatternEditor::alphaEnter()
{
    alphaPending = -1;
    alphaHeldGap = 0;
    alphaHistoryCount = 0;
    gamepadEnter(); // same cursor, note and instrument
    keyboardInitBase();

    melodicMode = kPadModeAlpha;
    matrixRefreshActionButtons();
    melodicShowTitleBar();
    melodicLightUp();
}

void cPatternEditor::alphaToggleKeyboard()
{
    melodicReleaseHeld();
    alphaZigzag = !alphaZigzag;
    showStep();
    display.synchronizeRefresh();
    melodicLightUp();
}

// note of a pad of the keyboard, -1 = empty pad
int cPatternEditor::alphaNoteForPad(uint8_t row, uint8_t col)
{
    int offset = -1;
    if (!alphaZigzag)
    {
        offset = (kMatrixRows - 1 - row) * 9 + (col - kAlphaGapCols);
    }
    else if (col >= 5)
    {
        // pairs of rows: C to C, two fingers, going up to the left
        const bool upper = (row % 2) == 0;
        if (upper && col == 5)
            return -1;
        offset = 2 * (kMatrixCols - 1 - col) + (upper ? 1 : 0) + (row < 2 ? 12 : 0);
    }
    if (offset < 0 || keyboardBase + offset > Sequencer::STEP_NOTE_MAX)
        return -1;
    return keyboardBase + offset;
}

// One entry at the cursor (a note, a note off, or nothing), then the cursor moves by the gap
void cPatternEditor::alphaInscribe(bool write, int8_t note, uint8_t gap)
{
    const uint8_t track = trackerPattern.actualTrack;
    auto& tr = sequencer.getPatternToUI()->track[track];
    const int16_t stepIdx = trackerPattern.actualStep;
    auto& step = tr.step[stepIdx];

    if (alphaHistoryTrack != track || alphaHistoryPattern != mtProject.values.actualPattern)
    {
        alphaHistoryCount = 0;
        alphaHistoryTrack = track;
        alphaHistoryPattern = mtProject.values.actualPattern;
    }
    const int8_t chordSlot = matrixFindFxSlot(step, Sequencer::strFxConsts::FX_TYPE_MIDI_CHORD);
    const uint8_t chordVal = (chordSlot >= 0) ? step.fx[chordSlot].value : 0;
    alphaHistory[alphaHistoryHead] = {
        (uint8_t)stepIdx, step.note, step.instrument, chordSlot, chordVal, write
    };
    alphaHistoryHead = (alphaHistoryHead + 1) % kAlphaHistorySize;
    if (alphaHistoryCount < kAlphaHistorySize)
        alphaHistoryCount++;

    if (write)
    {
        newFileManager.storePatternUndoRevision();
        step.note = note;
        if (chordSlot >= 0)
        {
            step.fx[chordSlot].type = Sequencer::strFxConsts::FX_TYPE_NONE;
            step.fx[chordSlot].value = 0;
        }
        if (note >= 0)
        {
            step.instrument = gamepadInstrForTrack();
            gamepadNote = note;
        }
        newFileManager.setActualPatternStructChanged();
    }

    gamepadGoTo((stepIdx + gap) % (std::min<int>(tr.length, Sequencer::MAXSTEP) + 1));
}

// Back: cancels the last entry and returns to its step
void cPatternEditor::alphaBack()
{
    if (alphaHistoryTrack != trackerPattern.actualTrack ||
        alphaHistoryPattern != mtProject.values.actualPattern)
    {
        alphaHistoryCount = 0;
    }
    if (alphaHistoryCount == 0)
        return;

    alphaHistoryHead = (alphaHistoryHead + kAlphaHistorySize - 1) % kAlphaHistorySize;
    alphaHistoryCount--;
    const AlphaHistory entry = alphaHistory[alphaHistoryHead];

    if (entry.wrote)
    {
        auto& step =
          sequencer.getPatternToUI()->track[trackerPattern.actualTrack].step[entry.step];
        newFileManager.storePatternUndoRevision();
        step.note = entry.note;
        step.instrument = entry.instrument;
        if (entry.chordSlot >= 0)
        {
            step.fx[entry.chordSlot].type = Sequencer::strFxConsts::FX_TYPE_MIDI_CHORD;
            step.fx[entry.chordSlot].value = entry.chordVal;
        }
        newFileManager.setActualPatternStructChanged();
    }
    gamepadGoTo(entry.step);
}

void cPatternEditor::alphaClearStep()
{
    auto& step = sequencer.getPatternToUI()
                   ->track[trackerPattern.actualTrack]
                   .step[trackerPattern.actualStep];
    if (step.note == Sequencer::STEP_NOTE_EMPTY)
        return;
    newFileManager.storePatternUndoRevision();
    melodicClearNote(step);
    newFileManager.setActualPatternStructChanged();
    gamepadGoTo(trackerPattern.actualStep);
}

void cPatternEditor::alphaPadEvent(uint8_t pad, uint8_t state)
{
    const uint8_t row = pad / kMatrixCols;
    const uint8_t col = pad % kMatrixCols;
    const bool shift = buttons->isButtonPressed(interfaceButtonShift);

    if (col >= kAlphaGapCols) // keyboard
    {
        if (state == buttonRelease)
        {
            keyboardNoteOff(pad);
            melodicLightUp();
            return;
        }
        const int note = alphaNoteForPad(row, col);
        if (note < 0)
            return;
        keyboardNoteOn(pad, note);
        if (alphaHeldGap > 0)
        {
            alphaHeldGapUsed = true;
            alphaPending = -1;
            alphaInscribe(true, note, alphaHeldGap);
        }
        else
        {
            alphaPending = note;
            melodicShowTitleBar();
            melodicLightUp();
        }
        return;
    }

    if (row < 3) // gaps
    {
        const uint8_t gap = row * 3 + col + 1;
        if (state == buttonPress)
        {
            if (shift)
            {
                // note off; a note heard but not written stays pending
                alphaInscribe(true, Sequencer::STEP_NOTE_OFF_DEFAULT, gap);
                return;
            }
            alphaHeldGap = gap;
            alphaHeldGapUsed = false;
            melodicLightUp();
        }
        else if (gap == alphaHeldGap)
        {
            alphaHeldGap = 0;
            if (alphaHeldGapUsed)
            {
                melodicLightUp();
                return;
            }
            const int8_t note = alphaPending;
            alphaPending = -1; // a note is written once: the next tap is a silence
            alphaInscribe(note >= 0, note, gap);
        }
        return;
    }

    if (state != buttonPress)
        return;
    if (col == 1)
    {
        if (shift)
            alphaClearStep();
        else
            alphaBack();
        return;
    }
    keyboardOctave(col == 0 ? -1 : 1);
    melodicShowTitleBar();
    melodicLightUp();
}

// right = "Step 37/64 : E3 (C4)", the note heard and not written yet is in brackets
void cPatternEditor::alphaShowTitleBar()
{
    if (mtConfig.general.patternInfo != 0)
        return;

    snprintf(matrixTitleLeft,
             sizeof(matrixTitleLeft),
             "ALPHANUM | Track %d",
             trackerPattern.actualTrack + 1);
    titleBar->setTitle(matrixTitleLeft);

    const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
    const int8_t note = tr.step[clamp<int>(trackerPattern.actualStep, 0, Sequencer::MAXSTEP)].note;
    const char* stepText = "---";
    if (note >= 0)
        stepText = mtNotes[note];
    else if (note != Sequencer::STEP_NOTE_EMPTY)
        stepText = "OFF";

    char pending[10] = "";
    if (alphaPending >= 0)
        snprintf(pending, sizeof(pending), " (%s)", mtNotes[alphaPending]);

    snprintf(rightTitleBarLabel,
             sizeof(rightTitleBarLabel),
             "Step %d/%d : %s%s",
             trackerPattern.actualStep + 1,
             tr.length + 1,
             stepText,
             pending);
    titleBar->showRightLabel(true);
    titleBar->setRightLabel(rightTitleBarLabel);
}

void cPatternEditor::alphaLightUp()
{
    padsBacklight.clearGlobalPads(1, 1, 0);

    const uint8_t front = mtConfig.values.padsLightFront;
    const uint8_t mid = mtConfig.values.padsLightBack;
    const uint8_t dim = mtConfig.values.padsLightBackDim;

    gamepadLastPlayStep =
      sequencer.isStop()
        ? -1
        : (int16_t)sequencer.ptrPlayer->track[trackerPattern.actualTrack].actual_pos;

    for (uint8_t gap = 1; gap <= 9; gap++)
    {
        const uint8_t pad = ((gap - 1) / 3) * kMatrixCols + (gap - 1) % 3;
        padsBacklight.setBackLayer(1, gap == alphaHeldGap ? front : dim, pad);
    }
    const uint8_t lastRow = (kMatrixRows - 1) * kMatrixCols;
    padsBacklight.setBackLayer(1, dim, lastRow);
    padsBacklight.setBackLayer(1, alphaHistoryCount > 0 ? mid : dim, lastRow + 1);
    padsBacklight.setBackLayer(1, dim, lastRow + 2);

    const int strongNote = keyboardHeldNote >= 0 ? keyboardHeldNote : alphaPending;
    for (uint8_t row = 0; row < kMatrixRows; row++)
    {
        for (uint8_t col = kAlphaGapCols; col < kMatrixCols; col++)
            keyboardLightKey(row * kMatrixCols + col, alphaNoteForPad(row, col), strongNote);
    }
}

// ##############################################################################################
// ###############################           RHYTHM FIRST           #############################
// ##############################################################################################
// Rhythm pass : columns 0-7 = 32 steps, F5 to F8 = tap while the pattern plays.
// Pitch pass  : rows 0-1 = the 16 steps around the waiting note ("Notes 1st": the list),
//               rows 2-3 = one octave of piano, white keys at the bottom.
// "Rhythm 1st": the taps write the default note, then each key gives its pitch to the next note.
// "Notes 1st" : the keys fill a list, then each tap takes the next pitch of the list.

enum RhythmFunction : uint8_t
{
    rfNone = 0,
    rfErase
};

static constexpr uint8_t kRhythmFunctions[kMatrixRows - 1][4] = {
    { rfNone, rfNone, rfNone, rfNone },
    { rfErase, rfNone, rfNone, rfNone },
    { rfNone, rfNone, rfNone, rfNone },
};

static constexpr uint8_t kRhythmWindow = 2 * kMatrixStepCols;

// semitones above the octave, -1 = no key
static constexpr int8_t kRhythmPiano[2][kMatrixStepCols] = {
    { -1, 1, 3, -1, 6, 8, 10, -1 },
    { 0, 2, 4, 5, 7, 9, 11, 12 },
};

static void functRhythmOrder()
{
    PTE->rhythmToggleOrder();
}

static void functRhythmUndo()
{
    PTE->rhythmUndoRedo(true);
}

static void functRhythmRedo()
{
    PTE->rhythmUndoRedo(false);
}

static void functRhythmTap(uint8_t button, uint8_t state)
{
    PTE->rhythmFunctionButton(button, state);
}

void cPatternEditor::setActionButtonRhythmFunct()
{
    ip->setButtonObj(interfaceButton0, buttonPress, functRhythmOrder);
    ip->setButtonObj(interfaceButton1, functChangePatternLength);
    ip->setButtonObj(interfaceButton2, buttonPress, functRhythmUndo);
    ip->setButtonObj(interfaceButton3, buttonPress, functRhythmRedo);
    ip->setButtonObj(interfaceButton4, functRhythmTap);
    ip->setButtonObj(interfaceButton5, functRhythmTap);
    ip->setButtonObj(interfaceButton6, functRhythmTap);
    ip->setButtonObj(interfaceButton7, functRhythmTap);
}

void cPatternEditor::rhythmEnter()
{
    rhythmListCount = 0;
    rhythmListPos = 0;
    gamepadEnter(); // same default note and instrument
    keyboardBase = (gamepadNote / 12) * 12; // the only octave shown is the one of the current note

    melodicMode = kPadModeRhythm;
    rhythmPage = (trackerPattern.actualStep / kMatrixStepsPerPage) % kMatrixPages;
    matrixRefreshActionButtons();
    rhythmSetPass(rhythmNotesFirst);
}

// F5: changes the pass. F6 to F8: taps in the rhythm pass, octave and back in the pitch pass.
void cPatternEditor::rhythmFunctionButton(uint8_t button, uint8_t state)
{
    if (button < interfaceButton4 || button > interfaceButton7)
        return;

    if (button > interfaceButton4 && !rhythmPitchPass)
    {
        rhythmTap(button, state);
        return;
    }
    if (state != buttonPress)
        return;

    switch (button)
    {
        case interfaceButton4: rhythmSetPass(!rhythmPitchPass); break;
        case interfaceButton5:
        case interfaceButton6:
            keyboardBase = clamp<int>(keyboardBase + (button == interfaceButton6 ? 12 : -12),
                                      0,
                                      Sequencer::STEP_NOTE_MAX / 12 * 12);
            showActionButtonRhythmLabels();
            melodicLightUp();
            break;
        case interfaceButton7: rhythmBack(); break;
        default: break;
    }
}

bool cPatternEditor::rhythmIsPerc(uint8_t instr)
{
#ifdef FEATURE_SYNTH
    return isSynthInstrument(instr) && engine.isPercSynth(instr - SYNTH_INSTRUMENTS_START_IDX);
#else
    return false;
#endif
}

// slices of a sample in one of the two slice play modes, 0 = not sliced
uint8_t cPatternEditor::rhythmSliceCount(uint8_t instr)
{
    if (!isSampleInstrument(instr))
        return 0;
    const auto& sample = mtProject.instrument[instr];
    const bool sliced =
      sample.playMode == playModeSlice || sample.playMode == playModeBeatSlice;
    return sliced ? std::min<uint8_t>(sample.sliceNumber, MAX_SLICE_NUMBER) : 0;
}

// loaded samples on the sample tracks, and the synths that are on
bool cPatternEditor::rhythmCanPlay(uint8_t instr)
{
    if (isSampleInstrument(instr))
        return isSampleTrack(trackerPattern.actualTrack) && mtProject.instrument[instr].isActive;
#ifdef FEATURE_SYNTH
    if (isSynthInstrument(instr))
        return mtProject.values.synthPart[instr - SYNTH_INSTRUMENTS_START_IDX].voiceCount > 0;
#endif
    return false;
}

// what a tap plays. Not assigned: a PERC element on a PERC track, else the note of the track.
// With "notes first" the taps take the pitches of the list.
cPatternEditor::RhythmSound cPatternEditor::rhythmTapSound(uint8_t tapIdx)
{
    RhythmSound sound;
    if (!rhythmNotesFirst)
    {
        sound = rhythmTaps[trackerPattern.actualTrack][tapIdx];
        if (sound.instr != 0xFF && (isSynthInstrument(sound.instr) || rhythmCanPlay(sound.instr)))
            return sound;
    }
    sound.instr = gamepadInstrForTrack();
    sound.slice = -1;
    sound.note = (!rhythmNotesFirst && rhythmIsPerc(sound.instr)) ? kPercElements[tapIdx].note
                                                                  : rhythmNextNote(false);
    return sound;
}

// two lines per tap: "Kick" / "PERC", "Slice 5" / "break", "hat" / "C5", "Tap"
void cPatternEditor::rhythmFillTapTexts()
{
    for (uint8_t i = 0; i < kRhythmTaps; i++)
    {
        char* top = rhythmTapText[i][0];
        char* bottom = rhythmTapText[i][1];
        const size_t len = sizeof(rhythmTapText[i][0]);
        const RhythmSound sound = rhythmTapSound(i);
        const bool assigned = !rhythmNotesFirst &&
                              rhythmTaps[trackerPattern.actualTrack][i].instr == sound.instr;

        snprintf(top, len, "Tap");
        bottom[0] = 0;
        if (rhythmNotesFirst)
            continue;
        if (assigned || rhythmIsPerc(sound.instr))
            rhythmSoundTexts(sound, top, bottom, len);
    }
}

// slice played by a sound of a sliced sample, 0 = first one
int cPatternEditor::rhythmSoundSlice(const RhythmSound& sound)
{
    if (sound.slice >= 0)
        return sound.slice;
    const auto& sample = mtProject.instrument[sound.instr];
    return sample.playMode == playModeBeatSlice ? sound.note - FIRST_BEAT_SLICE_NOTE
                                                : sample.selectedSlice;
}

// false = sample not loaded, or synth switched off
static bool rhythmSoundReady(const cPatternEditor::RhythmSound& sound)
{
    if (isSampleInstrument(sound.instr))
        return mtProject.instrument[sound.instr].isActive;
#ifdef FEATURE_SYNTH
    if (isSynthInstrument(sound.instr))
        return mtProject.values.synthPart[sound.instr - SYNTH_INSTRUMENTS_START_IDX].voiceCount > 0;
#endif
    return true; // MIDI
}

// two lines for the label of an F key
void cPatternEditor::rhythmSoundTexts(const RhythmSound& sound, char* top, char* bottom, size_t len)
{
    if (rhythmIsPerc(sound.instr))
    {
        snprintf(top, len, "%s", percElementName(sound.note));
        snprintf(bottom, len, "PERC");
    }
    else if (!rhythmSoundReady(sound))
    {
        snprintf(top, len, "No sound");
        bottom[0] = 0;
    }
    else if (rhythmSliceCount(sound.instr) > 0)
    {
        snprintf(top, len, "Slice %d", rhythmSoundSlice(sound) + 1);
        snprintf(bottom, len, "%.9s", mtProject.instrument[sound.instr].sample.file_name);
    }
    else if (isSampleInstrument(sound.instr))
    {
        snprintf(top, len, "%.9s", mtProject.instrument[sound.instr].sample.file_name);
        snprintf(bottom, len, "%s", mtNotes[sound.note]);
    }
    else if (isSynthInstrument(sound.instr))
    {
        snprintf(top, len, "Synth %d", sound.instr - SYNTH_INSTRUMENTS_START_IDX + 1);
        snprintf(bottom, len, "%s", mtNotes[sound.note]);
    }
    else
    {
        snprintf(top, len, "MIDI");
        snprintf(bottom, len, "%s", mtNotes[sound.note]);
    }
}

// jog wheel while a tap is held: PERC element, slice, or pitch
void cPatternEditor::rhythmTapJog(int8_t direction)
{
    RhythmSound sound = rhythmTapSound(rhythmHeldTap);
    const int slices = rhythmSliceCount(sound.instr);
    if (rhythmIsPerc(sound.instr))
    {
        int element = kPercElementsCount - 1; // tom
        for (int i = 0; i < kPercElementsCount; i++)
        {
            if (kPercElements[i].name == percElementName(sound.note) ||
                kPercElements[i].note == sound.note)
            {
                element = i;
                break;
            }
        }
        element = (element + kPercElementsCount + direction) % kPercElementsCount;
        sound.note = kPercElements[element].note;
    }
    else if (slices > 0)
    {
        const bool beat = mtProject.instrument[sound.instr].playMode == playModeBeatSlice;
        int slice = beat ? sound.note - FIRST_BEAT_SLICE_NOTE : sound.slice;
        slice = (clamp<int>(slice, 0, slices - 1) + slices + direction) % slices;
        if (beat)
            sound.note = FIRST_BEAT_SLICE_NOTE + slice;
        else
            sound.slice = slice;
    }
    else
    {
        sound.note = clamp<int>(sound.note + direction, 0, Sequencer::STEP_NOTE_MAX);
    }
    rhythmTapAssign(sound);
}

// arrows while a tap is held: next / previous loaded sample or synth
void cPatternEditor::rhythmTapInstrument(int8_t direction)
{
#ifdef FEATURE_SYNTH
    const int total = SYNTH_INSTRUMENTS_START_IDX + kSynthInstrumentsCount;
#else
    const int total = kSampleInstrumentsCount;
#endif
    int instr = rhythmTapSound(rhythmHeldTap).instr;
    for (int i = 0; i < total; i++)
    {
        instr = (instr + total + direction) % total;
        if (rhythmCanPlay(instr))
            break;
    }
    if (!rhythmCanPlay(instr))
        return;

    RhythmSound sound;
    sound.instr = instr;
    const uint8_t slices = rhythmSliceCount(instr);
    if (rhythmIsPerc(instr))
    {
        sound.note = kPercElements[rhythmHeldTap].note;
    }
    else if (slices > 0)
    {
        // starts on the slice selected in the sample editor
        const uint8_t slice = std::min<uint8_t>(mtProject.instrument[instr].selectedSlice, slices - 1);
        if (mtProject.instrument[instr].playMode == playModeBeatSlice)
            sound.note = FIRST_BEAT_SLICE_NOTE + slice;
        else
            sound.slice = slice;
    }
    rhythmTapAssign(sound);
}

int8_t cPatternEditor::rhythmHeldTapKey() const
{
    if (rhythmHeldTap < 0 || melodicMode != kPadModeRhythm || rhythmPitchPass ||
        !buttons->isButtonPressed(interfaceButton5 + rhythmHeldTap))
        return -1;
    return rhythmHeldTap;
}

// new sound of the held tap. The hit it has just written follows.
void cPatternEditor::rhythmTapAssign(const RhythmSound& sound)
{
    rhythmTaps[trackerPattern.actualTrack][rhythmHeldTap] = sound;
    bool fxFull = false;
    if (rhythmHeldStep >= 0)
    {
        if (rhythmHeldPattern != mtProject.values.actualPattern ||
            rhythmHeldTrack != trackerPattern.actualTrack)
        {
            rhythmHeldStep = -1;
        }
        else
        {
            auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
            if (rhythmHeldStep <= tr.length && rhythmHeldStep <= Sequencer::MAXSTEP)
            {
                auto& step = tr.step[rhythmHeldStep];
                if (matrixCanWriteSound(tr, step, sound))
                {
                    rhythmWriteSound(step, sound);
                    newFileManager.setActualPatternStructChanged();
                    refreshPattern();
                    melodicLightUp();
                }
                else
                {
                    fxFull = true;
                }
            }
        }
    }
    rhythmAudition(sound);
    showActionButtonRhythmLabels();
    rhythmShowTap();
    if (fxFull && mtConfig.general.patternInfo == 0)
        titleBar->setRightLabel("FX full : no room for the slice");
}

// title while a tap is held: "F6 : Kick (PERC)", "F7 : break - slice 5/16", "F8 : hat - C5"
void cPatternEditor::rhythmShowTap()
{
    if (mtConfig.general.patternInfo != 0 || rhythmHeldTapKey() < 0)
        return;
    const RhythmSound sound = rhythmTapSound(rhythmHeldTap);
    char key[4];
    snprintf(key, sizeof(key), "F%d", rhythmHeldTap + 6);
    rhythmSoundTitle(sound, key, rightTitleBarLabel, 36);
    titleBar->setRightLabel(rightTitleBarLabel);
}

void cPatternEditor::rhythmSoundTitle(const RhythmSound& sound,
                                      const char* key,
                                      char* out,
                                      size_t len)
{
    const uint8_t slices = rhythmSliceCount(sound.instr);
    const char* name =
      isSampleInstrument(sound.instr) ? mtProject.instrument[sound.instr].sample.file_name : "";
    if (rhythmIsPerc(sound.instr))
        snprintf(out, len, "%s : %s (PERC)", key, percElementName(sound.note));
    else if (!rhythmSoundReady(sound))
        snprintf(out, len, "%s : no sound", key);
    else if (slices > 0)
        snprintf(out,
                 len,
                 "%s : %.*s - slice %d/%d",
                 key,
                 strlen(key) > 3 ? 10 : 14, // the title holds 35 characters
                 name,
                 rhythmSoundSlice(sound) + 1,
                 slices);
    else if (isSampleInstrument(sound.instr))
        snprintf(out, len, "%s : %.20s - %s", key, name, mtNotes[sound.note]);
    else
        snprintf(out,
                 len,
                 "%s : %s - %s",
                 key,
                 isSynthInstrument(sound.instr) ? "synth" : "MIDI",
                 mtNotes[sound.note]);
}

// plays a sound at stop, without writing it
void cPatternEditor::rhythmAudition(const RhythmSound& sound)
{
    if (!gamepadStopPreview())
        return;
    const uint8_t savedInstr = gamepadInstr;
    gamepadInstr = sound.instr;
    if (sound.slice >= 0 && isSampleInstrument(sound.instr))
    {
        // the manual note plays the selected slice
        auto& selected = mtProject.instrument[sound.instr].selectedSlice;
        const uint8_t savedSlice = selected;
        selected = sound.slice;
        padNoteOn(sound.note, false);
        selected = savedSlice;
    }
    else
    {
        padNoteOn(sound.note, false);
    }
    gamepadInstr = savedInstr;
}

void cPatternEditor::rhythmWriteSound(Sequencer::strPattern::strTrack::strStep& step,
                                      const RhythmSound& sound)
{
    const auto type = Sequencer::strFxConsts::FX_TYPE_SAMPLE_SLICE;
    step.note = sound.note;
    step.instrument = sound.instr;
    int8_t slot = matrixFindFxSlot(step, type);
    if (sound.slice >= 0)
    {
        if (slot < 0)
            slot = matrixAllocFxSlot(
              sequencer.getPatternToUI()->track[trackerPattern.actualTrack], step, type);
        if (slot >= 0)
            step.fx[slot] = { (uint8_t)type, (uint8_t)sound.slice };
    }
    else if (slot >= 0)
    {
        step.fx[slot] = { 0, 0 };
    }
}

// Delete held in playback erases the notes that pass, as the erase pad does. false = native Delete
bool cPatternEditor::rhythmEraseKey(uint8_t state)
{
    if (rhythmPitchPass || fillState > 0 || buttons->isButtonPressed(interfaceButtonShift))
        return false;
    if (state == buttonPress && !sequencer.isPlay())
        return false;
    if (state == buttonHold)
        return rhythmErasing;
    if (state == buttonPress || rhythmErasing)
    {
        rhythmErasing = (state == buttonPress);
        rhythmErasePos = -1;
        rhythmErasePassed();
        melodicLightUp();
    }
    return true;
}

void cPatternEditor::rhythmSetPass(bool pitchPass)
{
    melodicReleaseHeld();
    rhythmPitchPass = pitchPass;
    rhythmTakeOpen = false;
    rhythmPitchOpen = false;
    if (pitchPass)
        rhythmPitchStep = rhythmFindNote(-1, 1);
    else
        rhythmListPos = 0;
    showActionButtonRhythmLabels();
    melodicShowTitleBar();
    melodicLightUp();
}

// Changing the order erases nothing and starts the first pass of the new order
void cPatternEditor::rhythmToggleOrder()
{
    rhythmNotesFirst = !rhythmNotesFirst;
    rhythmSetPass(rhythmNotesFirst);
}

void cPatternEditor::rhythmUndoRedo(bool undo)
{
    if (undo)
        newFileManager.undoPattern();
    else
        newFileManager.redoPattern();
    focusOnActual();
    showLength();
    melodicAfterUndo();
}

// next / previous note of the track, loops at both ends, -1 = no note
int16_t cPatternEditor::rhythmFindNote(int16_t from, int8_t direction)
{
    const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
    const int count = std::min<int>(tr.length, Sequencer::MAXSTEP) + 1;
    int pos = from;
    for (int i = 0; i < count; i++)
    {
        pos += direction;
        if (pos >= count)
            pos = 0;
        if (pos < 0)
            pos = count - 1;
        if (tr.step[pos].note >= 0)
            return pos;
    }
    return -1;
}

// pitch of the next point of the rhythm
int8_t cPatternEditor::rhythmNextNote(bool consume)
{
    if (!rhythmNotesFirst || rhythmListCount == 0)
        return gamepadNote;
    const int8_t note = rhythmList[rhythmListPos % rhythmListCount];
    if (consume)
        rhythmListPos = (rhythmListPos + 1) % rhythmListCount;
    return note;
}

void cPatternEditor::rhythmOpenTake()
{
    // at stop each edit has its own revision, in playback the whole take has one
    if (!rhythmTakeOpen || sequencer.isStop())
        newFileManager.storePatternUndoRevision();
    rhythmTakeOpen = !sequencer.isStop();
}

void cPatternEditor::rhythmTap(uint8_t button, uint8_t state)
{
    if (button < interfaceButton5 || button > interfaceButton7)
        return;
    const uint8_t tapIdx = button - interfaceButton5;

    if (state != buttonPress)
    {
        if (state == buttonRelease)
        {
            if (rhythmHeldTap == tapIdx)
            {
                rhythmHeldTap = -1;
                rhythmHeldStep = -1;
            }
            display.setControlColors(label[button], display.getTheme().activeLabelsColors);
            display.refreshControl(label[button]);
        }
        return;
    }

    // sound and position first, the screen afterwards
    const uint8_t track = trackerPattern.actualTrack;
    const RhythmSound sound = rhythmTapSound(tapIdx);
    rhythmHeldTap = tapIdx;
    rhythmHeldStep = -1;
    rhythmLastTap = tapIdx; // the step pads place the same sound

    gamepadAuditionStop();
    const int16_t stepIdx = sequencer.tapNote(track, sound.note, sound.instr, true, sound.slice);

    display.setControlColors(label[button], display.getTheme().inactiveLabelsColors);
    display.refreshControl(label[button]);

    if (stepIdx < 0)
    {
        rhythmAudition(sound); // stopped: only heard
        rhythmShowTap();
        return;
    }

    auto& tr = sequencer.getPatternToUI()->track[track];
    if (stepIdx > tr.length || stepIdx > Sequencer::MAXSTEP)
        return;
    auto& step = tr.step[stepIdx];

    bool fxFull = false;
    // a take adds to the track; "notes first" replaces the pitch of an occupied step
    if (step.note < 0 || rhythmNotesFirst)
    {
        if (step.note < 0 && !matrixCanWriteSound(tr, step, sound))
        {
            fxFull = true;
        }
        else
        {
            rhythmOpenTake();
            if (step.note < 0)
                rhythmWriteSound(step, sound);
            step.note = sound.note;
            rhythmHeldStep = stepIdx;
            rhythmHeldPattern = mtProject.values.actualPattern;
            rhythmHeldTrack = track;
            newFileManager.setActualPatternStructChanged();
            refreshPattern();
        }
    }
    // one sound per step on a track
    const bool taken = !fxFull && (step.note != sound.note || step.instrument != sound.instr);
    if (!fxFull)
        rhythmNextNote(true);
    melodicShowTitleBar();
    melodicLightUp();
    if (fxFull && mtConfig.general.patternInfo == 0)
    {
        titleBar->setRightLabel("FX full : no room for the slice");
    }
    else if (taken && !rhythmNotesFirst && mtConfig.general.patternInfo == 0)
    {
        snprintf(rightTitleBarLabel,
                 sizeof(rightTitleBarLabel),
                 "Step %d is taken : %s",
                 stepIdx + 1,
                 rhythmIsPerc(step.instrument) ? percElementName(step.note) : mtNotes[step.note]);
        titleBar->setRightLabel(rightTitleBarLabel);
    }
}

// step pad of the rhythm pass
void cPatternEditor::rhythmToggleStep(uint16_t stepIdx)
{
    const uint8_t track = trackerPattern.actualTrack;
    auto& tr = sequencer.getPatternToUI()->track[track];
    if (stepIdx > tr.length || stepIdx > Sequencer::MAXSTEP)
        return;
    auto& step = tr.step[stepIdx];

    const bool place = step.note < 0;
    bool fxFull = false;
    if (place)
    {
        const RhythmSound sound = rhythmTapSound(rhythmLastTap);
        if (!matrixCanWriteSound(tr, step, sound))
        {
            fxFull = true;
        }
        else
        {
            rhythmOpenTake();
            rhythmWriteSound(step, sound);
            rhythmNextNote(true);
            newFileManager.setActualPatternStructChanged();
        }
    }
    else
    {
        rhythmOpenTake();
        melodicClearNote(step);
        newFileManager.setActualPatternStructChanged();
    }

    trackerPattern.actualStep = stepIdx;
    refreshPattern();
    melodicShowTitleBar();
    melodicLightUp();
    if (fxFull && mtConfig.general.patternInfo == 0)
        titleBar->setRightLabel("FX full : no room for the slice");
    else if (place && !fxFull)
        gamepadPreview(track, stepIdx);
}

// key of the pitch pass
void cPatternEditor::rhythmPitchKey(uint8_t pad, int8_t note)
{
    if (rhythmNotesFirst)
    {
        keyboardNoteOn(pad, note);
        if (rhythmListCount < kRhythmListSize)
            rhythmList[rhythmListCount++] = note;
        melodicShowTitleBar();
        melodicLightUp();
        return;
    }

    const uint8_t track = trackerPattern.actualTrack;
    auto& tr = sequencer.getPatternToUI()->track[track];
    if (rhythmPitchStep < 0 || tr.step[rhythmPitchStep].note < 0)
        rhythmPitchStep = rhythmFindNote(rhythmPitchStep, 1); // the rhythm changed meanwhile

    const uint8_t savedInstr = gamepadInstr;
    if (rhythmPitchStep >= 0)
        gamepadInstr = tr.step[rhythmPitchStep].instrument; // a kit has several
    keyboardNoteOn(pad, note);
    gamepadInstr = savedInstr;
    if (rhythmPitchStep < 0)
    {
        melodicLightUp();
        return; // no note on the track: only heard
    }

    if (!rhythmPitchOpen)
        newFileManager.storePatternUndoRevision();

    const int16_t edited = rhythmPitchStep;
    tr.step[edited].note = note; // FX, volume and microtiming stay
    gamepadNote = note;          // P-08
    newFileManager.setActualPatternStructChanged();

    rhythmPitchStep = rhythmFindNote(edited, 1);
    rhythmPitchOpen = rhythmPitchStep > edited; // a new pass starts when it loops

    trackerPattern.actualStep = rhythmPitchStep;
    refreshPattern();
    melodicShowTitleBar();
    melodicLightUp();
}

// "rhythm first": selects the next or previous note of the track, and plays it
void cPatternEditor::rhythmSelectNote(int8_t direction)
{
    if (rhythmNotesFirst)
        return;
    rhythmSelectStep(rhythmFindNote(rhythmPitchStep, direction));
}

// "rhythm first": this note waits for its pitch, -1 = no note on the track
void cPatternEditor::rhythmSelectStep(int16_t stepIdx)
{
    rhythmPitchStep = stepIdx;
    if (rhythmPitchStep >= 0)
    {
        gamepadGoTo(rhythmPitchStep);
        gamepadPreview(trackerPattern.actualTrack, rhythmPitchStep);
    }
    melodicShowTitleBar();
    melodicLightUp();
}

// first step, or first pitch of the list, shown on the two upper rows of the pitch pass
int16_t cPatternEditor::rhythmWindowStart()
{
    int pos = rhythmPitchStep >= 0 ? rhythmPitchStep : trackerPattern.actualStep;
    if (rhythmNotesFirst)
        pos = rhythmListCount > 0 ? rhythmListCount - 1 : 0;
    return (pos / kRhythmWindow) * kRhythmWindow;
}

int cPatternEditor::rhythmNoteForPad(uint8_t row, uint8_t col) const
{
    if (row < kMatrixRows - 2 || kRhythmPiano[row - (kMatrixRows - 2)][col] < 0)
        return -1;
    const int note = keyboardBase + kRhythmPiano[row - (kMatrixRows - 2)][col];
    return note <= Sequencer::STEP_NOTE_MAX ? note : -1;
}

// "rhythm first": returns to the previous note; "notes first": removes the last pitch
void cPatternEditor::rhythmBack()
{
    if (!rhythmPitchPass)
        return;
    if (rhythmNotesFirst)
    {
        if (rhythmListCount > 0)
            rhythmListCount--;
    }
    else
    {
        rhythmSelectNote(-1);
        return;
    }
    melodicShowTitleBar();
    melodicLightUp();
}

// Erase pad held in playback: clears the steps under the playhead. A note is heard one last time,
// because it has just been fired when it is erased.
void cPatternEditor::rhythmErasePassed()
{
    if (!rhythmErasing || !sequencer.isPlay())
        return;

    const uint8_t track = trackerPattern.actualTrack;
    auto& tr = sequencer.getPatternToUI()->track[track];
    const int count = std::min<int>(tr.length, Sequencer::MAXSTEP) + 1;
    const int pos = sequencer.ptrPlayer->track[track].actual_pos;
    if (pos == rhythmErasePos || pos < 0 || pos >= count)
        return;

    // the screen can miss a step at a fast tempo: catch up, but not after a jump
    int first = pos;
    if (rhythmErasePos >= 0)
    {
        const int passed = (pos - rhythmErasePos + count) % count;
        if (passed <= 4)
            first = (rhythmErasePos + 1) % count;
    }
    rhythmErasePos = pos;

    bool changed = false;
    for (int s = first;; s = (s + 1) % count)
    {
        if (tr.step[s].note != Sequencer::STEP_NOTE_EMPTY)
        {
            if (!changed)
                rhythmOpenTake();
            changed = true;
            melodicClearNote(tr.step[s]);
        }
        if (s == pos)
            break;
    }
    if (changed)
    {
        newFileManager.setActualPatternStructChanged();
        refreshPattern();
        melodicShowTitleBar();
        melodicLightUp();
    }
}

void cPatternEditor::rhythmPadEvent(uint8_t pad, uint8_t state)
{
    const uint8_t row = pad / kMatrixCols;
    const uint8_t col = pad % kMatrixCols;

    if (col < kMatrixStepCols)
    {
        if (!rhythmPitchPass)
        {
            if (state == buttonPress)
                rhythmToggleStep(rhythmPage * kMatrixStepsPerPage + row * kMatrixStepCols + col);
            return;
        }
        if (state == buttonRelease)
        {
            keyboardNoteOff(pad);
            melodicLightUp();
            return;
        }
        if (state != buttonPress)
            return;
        if (row < kMatrixRows - 2)
        {
            if (rhythmNotesFirst)
                return; // the list is only shown
            const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
            const int16_t stepIdx = rhythmWindowStart() + row * kMatrixStepCols + col;
            if (stepIdx > tr.length || stepIdx > Sequencer::MAXSTEP)
                return;
            if (tr.step[stepIdx].note >= 0)
            {
                rhythmSelectStep(stepIdx);
            }
            else if (mtConfig.general.patternInfo == 0)
            {
                snprintf(rightTitleBarLabel,
                         sizeof(rightTitleBarLabel),
                         "Step %d : no note",
                         stepIdx + 1);
                titleBar->setRightLabel(rightTitleBarLabel);
            }
            return;
        }
        const int note = rhythmNoteForPad(row, col);
        if (note >= 0)
            rhythmPitchKey(pad, note);
        return;
    }

    if (row == kMatrixRows - 1)
    {
        if (state == buttonPress)
        {
            const int16_t page = col - kMatrixStepCols;
            if (rhythmPitchPass && !rhythmNotesFirst)
            {
                // goes to the first note of the page
                const int16_t first = page * kMatrixStepsPerPage;
                const int16_t found = rhythmFindNote(first - 1, 1);
                if (found >= first && found < first + kMatrixStepsPerPage)
                    rhythmSelectStep(found);
                return;
            }
            rhythmPage = page;
            melodicShowTitleBar();
            melodicLightUp();
        }
        return;
    }

    const uint8_t function = kRhythmFunctions[row][col - kMatrixStepCols];
    if (function == rfErase)
    {
        rhythmErasing = (state == buttonPress);
        rhythmErasePos = -1;
        rhythmErasePassed();
        melodicLightUp();
        return;
    }
    if (state != buttonPress)
        return;

    switch (function)
    {
        default: break;
    }
}

void cPatternEditor::rhythmShowTitleBar()
{
    if (mtConfig.general.patternInfo != 0)
        return;

    snprintf(matrixTitleLeft,
             sizeof(matrixTitleLeft),
             "RHYTHM FIRST | Track %d",
             trackerPattern.actualTrack + 1);
    titleBar->setTitle(matrixTitleLeft);

    const auto& tr = sequencer.getPatternToUI()->track[trackerPattern.actualTrack];
    if (rhythmPitchPass && !rhythmNotesFirst &&
        (rhythmPitchStep < 0 || rhythmPitchStep > tr.length || tr.step[rhythmPitchStep].note < 0))
    {
        rhythmPitchStep = rhythmFindNote(rhythmPitchStep, 1); // undo, other pattern or length
    }
    int total = 0;
    int rank = 0;
    for (int s = 0; s <= tr.length && s <= Sequencer::MAXSTEP; s++)
    {
        if (tr.step[s].note >= 0)
        {
            total++;
            if (s == rhythmPitchStep)
                rank = total;
        }
    }

    char* out = rightTitleBarLabel;
    const size_t len = sizeof(rightTitleBarLabel);
    const bool stopped = sequencer.isStop();
    rhythmShownStopped = stopped;
    if (rhythmPitchPass && rhythmNotesFirst)
    {
        snprintf(out,
                 len,
                 rhythmListCount > 0 ? "%d notes, last %s - F5 : rhythm" : "Play your notes, then F5",
                 rhythmListCount,
                 rhythmListCount > 0 ? mtNotes[rhythmList[rhythmListCount - 1]] : "");
    }
    else if (rhythmPitchPass)
    {
        if (rank > 0)
            snprintf(out,
                     len,
                     "Note %d/%d : %s - play a key",
                     rank,
                     total,
                     rhythmIsPerc(tr.step[rhythmPitchStep].instrument) ? percElementName(tr.step[rhythmPitchStep].note)
                                    : mtNotes[tr.step[rhythmPitchStep].note]);
        else
            snprintf(out, len, "No rhythm yet - F5 : back");
    }
    else if (rhythmNotesFirst && rhythmListCount > 0)
    {
        snprintf(out,
                 len,
                 stopped ? "Play, then tap - next %d/%d %s" : "Tap F6 F7 F8 - next %d/%d %s",
                 rhythmListPos % rhythmListCount + 1,
                 rhythmListCount,
                 mtNotes[rhythmNextNote(false)]);
    }
    else
    {
        if (!stopped)
            snprintf(out, len, "Tap F6 F7 F8 - %d hits", total);
        else if (total == 0)
            snprintf(out, len, "Play, then tap F6 F7 F8");
        else
            snprintf(out, len, "%d hits - F5 : choose notes", total);
    }
    titleBar->showRightLabel(true);
    titleBar->setRightLabel(rightTitleBarLabel);
}

void cPatternEditor::rhythmLightUp()
{
    padsBacklight.clearGlobalPads(1, 1, 0);

    const uint8_t front = mtConfig.values.padsLightFront;
    const uint8_t mid = mtConfig.values.padsLightBack;
    const uint8_t dim = mtConfig.values.padsLightBackDim;

    const uint8_t track = trackerPattern.actualTrack;
    const auto& tr = sequencer.getPatternToUI()->track[track];
    const bool stopped = sequencer.isStop();
    const int16_t playStep = stopped ? -1 : (int16_t)sequencer.ptrPlayer->track[track].actual_pos;
    gamepadLastPlayStep = playStep;
    if (stopped)
        rhythmTakeOpen = false; // the next take gets its own undo revision
    if (stopped != rhythmShownStopped)
        melodicShowTitleBar(); // the hint depends on the transport
    const int16_t window = rhythmWindowStart();
    if (rhythmPitchPass && !rhythmNotesFirst && rhythmPitchStep >= 0)
        rhythmPage = (rhythmPitchStep / kMatrixStepsPerPage) % kMatrixPages;

    for (uint8_t i = 0; i < kMatrixStepsPerPage; i++)
    {
        const uint8_t row = i / kMatrixStepCols;
        const uint8_t col = i % kMatrixStepCols;
        const uint8_t pad = row * kMatrixCols + col;

        if (rhythmPitchPass)
        {
            // strong = waiting note, mid = the other notes, dim = keys and playhead
            uint8_t level = 0;
            const int16_t pos = window + i;
            if (row >= kMatrixRows - 2)
            {
                if (rhythmNoteForPad(row, col) >= 0)
                    level = pad == keyboardHeldPad ? front : dim;
            }
            else if (rhythmNotesFirst)
            {
                if (pos < rhythmListCount)
                    level = pos == rhythmListCount - 1 ? front : mid;
            }
            else if (pos <= tr.length && pos <= Sequencer::MAXSTEP)
            {
                if (tr.step[pos].note < 0)
                    level = pos == playStep ? dim : 0;
                else if (pos == rhythmPitchStep)
                    level = front;
                else
                    level = pos == playStep ? dim : mid;
            }
            if (level > 0)
                padsBacklight.setBackLayer(1, level, pad);
            continue;
        }

        const int16_t stepIdx = rhythmPage * kMatrixStepsPerPage + i;
        if (stepIdx > tr.length || stepIdx > Sequencer::MAXSTEP)
            continue;
        const bool onNote = tr.step[stepIdx].note >= 0;
        if (onNote != (stepIdx == playStep)) // playhead = inverted pad
            padsBacklight.setBackLayer(1, front, pad);
    }

    for (uint8_t row = 0; row < kMatrixRows - 1; row++)
    {
        for (uint8_t i = 0; i < 4; i++)
        {
            uint8_t level = 0;
            switch (kRhythmFunctions[row][i])
            {
                case rfErase: level = rhythmErasing ? front : (rhythmPitchPass ? 0 : dim); break;
                default: break;
            }
            if (level > 0)
                padsBacklight.setBackLayer(1, level, row * kMatrixCols + kMatrixStepCols + i);
        }
    }

    for (uint8_t p = 0; p < kMatrixPages; p++)
    {
        if (p * kMatrixStepsPerPage > tr.length)
            break;
        padsBacklight.setBackLayer(1,
                                   p == rhythmPage ? front : dim,
                                   (kMatrixRows - 1) * kMatrixCols + kMatrixStepCols + p);
    }
}

// ##############################################################################################
// ###############################       MATRIX : DRUM KIT          #############################
// ##############################################################################################
// Tracks 1 to 4 hold one sound each, played by F5 to F8. A key plays the sound and selects its
// track, so the step pads show its steps. With Rec on and the pattern playing, the hit is written
// on the nearest step. Key held + jog wheel = sound of the track, + arrows = slice.

static void functMatrixKitMore()
{
    for (uint8_t button = interfaceButton1; button <= interfaceButton7; button++)
    {
        if (PTE->buttons->isButtonPressed(button))
            return;
    }
    PTE->actualActionButtonsPage = 1;
    PTE->refreshActualActionButtonPage();
}

static void functMatrixKitUndo()
{
    PTE->matrixKitUndoRedo(true);
}

static void functMatrixKitRedo()
{
    PTE->matrixKitUndoRedo(false);
}

static void functMatrixKitKey(uint8_t button, uint8_t state)
{
    PTE->matrixKitKey(button, state);
}

void cPatternEditor::setActionButtonMatrixKitFunct()
{
    ip->setButtonObj(interfaceButton0, buttonPress, functMatrixKitMore);
    ip->setButtonObj(interfaceButton1, functChangePatternLength);
    ip->setButtonObj(interfaceButton2, buttonPress, functMatrixKitUndo);
    ip->setButtonObj(interfaceButton3, buttonPress, functMatrixKitRedo);
    ip->setButtonObj(interfaceButton4, functMatrixKitKey);
    ip->setButtonObj(interfaceButton5, functMatrixKitKey);
    ip->setButtonObj(interfaceButton6, functMatrixKitKey);
    ip->setButtonObj(interfaceButton7, functMatrixKitKey);
}

static bool tapSoundEquals(const cPatternEditor::RhythmSound& a,
                           const cPatternEditor::RhythmSound& b)
{
    return a.instr == b.instr && a.note == b.note && a.slice == b.slice;
}

static cPatternEditor::RhythmSound tapSoundOfStep(
  const Sequencer::strPattern::strTrack::strStep& step)
{
    cPatternEditor::RhythmSound sound;
    sound.instr = step.instrument;
    sound.note = step.note;
    const int8_t slot = matrixFindFxSlot(step, Sequencer::strFxConsts::FX_TYPE_SAMPLE_SLICE);
    if (slot >= 0 && isSampleInstrument(step.instrument))
        sound.slice = step.fx[slot].value;
    return sound;
}

// first PERC synth that is on, -1 = none
static int matrixKitPercInstr()
{
#ifdef FEATURE_SYNTH
    for (int i = 0; i < kSynthInstrumentsCount; i++)
    {
        const int instr = SYNTH_INSTRUMENTS_START_IDX + i;
        if (PTE->rhythmIsPerc(instr) && mtProject.values.synthPart[i].voiceCount > 0)
            return instr;
    }
#endif
    return -1;
}

// track of the key held, -1 = none
int8_t cPatternEditor::matrixKitHeldKey() const
{
    if (matrixKitHeld < 0 || !matrixMode ||
        !buttons->isButtonPressed(interfaceButton4 + matrixKitHeld))
    {
        return -1;
    }
    return matrixKitHeld;
}

// Sound of a track: the one chosen, else the one of its first note, else a PERC element.
// Only the first two are kept, so that a PERC synth switched on later is found.
cPatternEditor::RhythmSound cPatternEditor::matrixKitSound(uint8_t track)
{
    RhythmSound& kept = matrixKitSounds[track];
    const bool unloaded = kept.instr != 0xFF && isSampleInstrument(kept.instr) &&
                          !mtProject.instrument[kept.instr].isActive;
    if (kept.instr != 0xFF && !unloaded)
        return kept;

    const auto& tr = sequencer.getPatternToUI()->track[track];
    for (int s = 0; s <= tr.length && s <= Sequencer::MAXSTEP; s++)
    {
        if (tr.step[s].note >= 0)
        {
            kept = tapSoundOfStep(tr.step[s]);
            return kept;
        }
    }

    kept = {};
    RhythmSound sound;
    const int perc = matrixKitPercInstr();
    if (perc >= 0)
    {
        sound.instr = perc;
        sound.note = kPercElements[track].note; // Kick, Snare, Closed HH, Open HH
    }
    else
    {
        sound.instr = sequencer.changeInstrumentInSpecificOrder(
          mtProject.values.lastUsedInstrument, 0, !isSampleTrack(track));
        sound.note = Sequencer::STEP_NOTE_DEFAULT;
    }
    return sound;
}

void cPatternEditor::forgetTapSounds()
{
    for (auto& sound : matrixKitSounds)
        sound = {};
    for (auto& change : matrixKitLog)
        change = {};
    for (auto& track : rhythmTaps)
    {
        for (auto& sound : track)
            sound = {};
    }
    matrixKitHeld = -1;
}

void cPatternEditor::matrixKitKey(uint8_t button, uint8_t state)
{
    if (button < interfaceButton4 || button > interfaceButton7)
        return;
    const uint8_t track = button - interfaceButton4;

    if (state != buttonPress)
    {
        if (state == buttonRelease && matrixKitHeld == track)
        {
            matrixKitHeld = -1;
            showActionButtonMatrixKitLabels();
            matrixShowTitleBar();
        }
        return;
    }

    // sound and position first, the screen afterwards
    const bool write = editMode == 1 || sequencer.isRec();
    const RhythmSound sound = matrixKitSound(track);
    gamepadAuditionStop();
    const int16_t stepIdx = sequencer.tapNote(track, sound.note, sound.instr, write, sound.slice);

    matrixKitHeld = track;
    matrixKitHitStep = -1;
    matrixKitEdited = false;
    matrixKitPattern = mtProject.values.actualPattern;

    if (track != trackerPattern.actualTrack)
    {
        matrixHeldMask = 0; // the pads held belong to the other track
        matrixCreatedMask = 0;
        matrixHeldEdited = false;
        matrixLastTouched = -1;
        trackerPattern.actualTrack = track;
    }
    trackerPattern.selectState = 1;
    trackerPattern.selectColumn = 0;
    isSelectingNow = 0;
    focusOnActual();

    if (stepIdx < 0)
        rhythmAudition(sound); // stopped: only heard

    matrixValidateStash();
    bool taken = false;
    auto& tr = sequencer.getPatternToUI()->track[track];
    if (write && stepIdx >= 0 && stepIdx <= tr.length && stepIdx <= Sequencer::MAXSTEP)
    {
        auto& step = tr.step[stepIdx];
        if (step.note >= 0)
        {
            taken = !tapSoundEquals(tapSoundOfStep(step), sound); // a take adds to the track
        }
        else if (matrixCanWriteSound(tr, step, sound))
        {
            rhythmOpenTake(); // one revision for the whole take, on the four tracks
            matrixKitHitBackup = step;
            matrixKitHitStep = stepIdx;
            rhythmWriteSound(step, sound);
            matrixStashNote[stepIdx] = Sequencer::STEP_NOTE_EMPTY;
            newFileManager.setActualPatternStructChanged();
        }
    }

    matrixKitShownTrack = track;
    refreshPattern();
    showActionButtonMatrixKitLabels();
    matrixShowTitleBar();
    matrixLightUp();
    if (taken && mtConfig.general.patternInfo == 0)
    {
        const auto& step = tr.step[stepIdx];
        snprintf(rightTitleBarLabel,
                 sizeof(rightTitleBarLabel),
                 "Step %d is taken : %s",
                 stepIdx + 1,
                 rhythmIsPerc(step.instrument) ? percElementName(step.note) : mtNotes[step.note]);
        titleBar->setRightLabel(rightTitleBarLabel);
    }
}

// jog wheel: the PERC elements, then the loaded samples, in one list that loops
void cPatternEditor::matrixKitJog(int8_t direction)
{
    const RhythmSound current = matrixKitSound(matrixKitHeld);
    const bool onPerc = rhythmIsPerc(current.instr);
    const int perc = onPerc ? current.instr : matrixKitPercInstr();
    const int total = kPercElementsCount + kSampleInstrumentsCount;

    int pos = (direction > 0) ? total - 1 : 0; // a sound out of the list: its first or last entry
    if (onPerc)
    {
        pos = 0;
        while (pos < kPercElementsCount - 1 &&
               strcmp(kPercElements[pos].name, percElementName(current.note)) != 0)
        {
            pos++; // the tom is the last one
        }
    }
    else if (isSampleInstrument(current.instr))
    {
        pos = kPercElementsCount + current.instr;
    }

    for (int i = 0; i < total; i++)
    {
        pos = (pos + total + direction) % total;
        RhythmSound sound;
        if (pos < kPercElementsCount)
        {
            if (perc < 0)
                continue;
            sound.instr = perc;
            sound.note = kPercElements[pos].note;
        }
        else
        {
            sound.instr = pos - kPercElementsCount;
            if (!rhythmCanPlay(sound.instr))
                continue;
            const uint8_t slices = rhythmSliceCount(sound.instr);
            if (slices > 0)
            {
                // starts on the slice selected in the sample editor
                const auto& sample = mtProject.instrument[sound.instr];
                const uint8_t slice = std::min<uint8_t>(sample.selectedSlice, slices - 1);
                if (sample.playMode == playModeBeatSlice)
                    sound.note = FIRST_BEAT_SLICE_NOTE + slice;
                else
                    sound.slice = slice;
            }
        }
        matrixKitSetSound(sound);
        return;
    }

    if (mtConfig.general.patternInfo == 0)
        titleBar->setRightLabel("No PERC synth, no sample loaded");
}

// arrows: slice of a sliced sample
void cPatternEditor::matrixKitSlice(int8_t direction)
{
    RhythmSound sound = matrixKitSound(matrixKitHeld);
    const int slices = rhythmSliceCount(sound.instr);
    if (slices == 0)
        return;
    const int slice =
      (clamp<int>(rhythmSoundSlice(sound), 0, slices - 1) + slices + direction) % slices;
    if (mtProject.instrument[sound.instr].playMode == playModeBeatSlice)
        sound.note = FIRST_BEAT_SLICE_NOTE + slice;
    else
        sound.slice = slice;
    matrixKitSetSound(sound);
}

// New sound of the track of the held key. The steps that had the old one follow, the others stay.
// The hit written by this press is removed: the key was held to choose, not to play.
void cPatternEditor::matrixKitSetSound(const RhythmSound& sound)
{
    const uint8_t track = matrixKitHeld;
    auto& tr = sequencer.getPatternToUI()->track[track];
    const int last = std::min<int>(tr.length, Sequencer::MAXSTEP);

    if (matrixKitPattern != mtProject.values.actualPattern) // the song went on to another pattern
    {
        matrixKitPattern = mtProject.values.actualPattern;
        matrixKitEdited = false;
        matrixKitHitStep = -1;
    }

    if (!matrixKitEdited)
    {
        matrixKitEdited = true;
        if (matrixKitHitStep >= 0)
        {
            tr.step[matrixKitHitStep] = matrixKitHitBackup;
            matrixKitHitStep = -1;
            newFileManager.setActualPatternStructChanged();
        }

        matrixKitBefore = matrixKitSound(track);
        matrixKitMask[0] = matrixKitMask[1] = 0;
        int firstStep = -1;
        for (int s = 0; s <= last; s++)
        {
            if (tr.step[s].note < 0 || !tapSoundEquals(tapSoundOfStep(tr.step[s]), matrixKitBefore))
                continue;
            matrixKitMask[s / 64] |= 1ULL << (s % 64);
            if (firstStep < 0)
                firstStep = s;
        }

        // the steps switched off come back with the new sound
        matrixValidateStash();
        for (int s = 0; s <= Sequencer::MAXSTEP; s++)
        {
            if (matrixStashNote[s] == matrixKitBefore.note &&
                matrixStashInstr[s] == matrixKitBefore.instr)
                matrixStashNote[s] = Sequencer::STEP_NOTE_EMPTY;
        }

        rhythmTakeOpen = false;
        if (firstStep >= 0)
        {
            newFileManager.storePatternUndoRevision(); // one per hold
            MatrixKitChange& change = matrixKitLog[matrixKitLogPos];
            change.track = track;
            change.pattern = matrixKitPattern;
            change.step = firstStep;
            change.before = matrixKitBefore;
            matrixKitLogPos = (matrixKitLogPos + 1) % kMatrixKitLogSize;
        }
    }

    int written = 0;
    int kept = 0;
    for (int s = 0; s <= last; s++)
    {
        if (!(matrixKitMask[s / 64] & (1ULL << (s % 64))))
            continue;
        auto& step = tr.step[s];
        const bool room = matrixCanWriteSound(tr, step, sound);
        rhythmWriteSound(step, room ? sound : matrixKitBefore);
        kept += room ? 0 : 1;
        written++;
    }

    matrixKitSounds[track] = sound;
    if (written > 0)
    {
        matrixKitLog[(matrixKitLogPos + kMatrixKitLogSize - 1) % kMatrixKitLogSize].after = sound;
        newFileManager.setActualPatternStructChanged();
    }

    if (sequencer.tapNote(track, sound.note, sound.instr, false, sound.slice) < 0)
        rhythmAudition(sound);

    refreshPattern();
    showActionButtonMatrixKitLabels();
    matrixShowTitleBar();
    matrixLightUp();
    if (kept > 0 && mtConfig.general.patternInfo == 0)
    {
        snprintf(rightTitleBarLabel,
                 sizeof(rightTitleBarLabel),
                 "FX full : %d step%s unchanged",
                 kept,
                 kept > 1 ? "s" : "");
        titleBar->setRightLabel(rightTitleBarLabel);
    }
}

void cPatternEditor::matrixKitUndoRedo(bool undo)
{
    if (undo)
        newFileManager.undoPattern();
    else
        newFileManager.redoPattern();
    focusOnActual();
    refreshPattern();
    showPattern();
    showLength();
    matrixKitAfterUndo(undo);
    lightUpPadBoard();
}

// The notes were restored: the sounds of the kit follow them, change after change
void cPatternEditor::matrixKitAfterUndo(bool undo)
{
    rhythmTakeOpen = false;
    matrixKitEdited = false;
    matrixKitHitStep = -1;
    for (int i = 0; i < kMatrixKitLogSize; i++)
    {
        const int idx = undo ? matrixKitLogPos + kMatrixKitLogSize - 1 - i : matrixKitLogPos + i;
        const MatrixKitChange& change = matrixKitLog[idx % kMatrixKitLogSize];
        if (change.track >= kMatrixKitTracks || change.pattern != mtProject.values.actualPattern)
            continue;
        const auto& step = sequencer.getPatternToUI()->track[change.track].step[change.step];
        const RhythmSound& from = undo ? change.after : change.before;
        const RhythmSound& to = undo ? change.before : change.after;
        RhythmSound& kept = matrixKitSounds[change.track];
        if (step.note >= 0 && tapSoundEquals(kept, from) && tapSoundEquals(tapSoundOfStep(step), to))
            kept = to;
    }
    matrixRefreshActionButtons();
    matrixShowTitleBar();
}

// title while a key is held: "Track 2 : Snare (PERC)"
void cPatternEditor::matrixKitShowSound()
{
    char key[10];
    snprintf(key, sizeof(key), "Track %d", matrixKitHeld + 1);
    rhythmSoundTitle(matrixKitSound(matrixKitHeld), key, rightTitleBarLabel, 36);
    titleBar->showRightLabel(true);
    titleBar->setRightLabel(rightTitleBarLabel);
}
