/* Game logic ported to C23 from Mitchell Sternke's SuperMarioBros-C
   source/SMB/SMB.cpp (https://github.com/MitchellSternke/SuperMarioBros-C).
   That project has no license; this port was requested by the smbr owner.
   MemoryAccess operators are explicit calls with the same flag effects.
   Data tables are not in this file: M() reads them from the ROM image. */
#include "smb.h"

// This is an automatically generated file.
// Do not edit directly.
//

void smb_code(Smb *e, int mode)
{
    switch (mode)
    {
    case 0:
        /* PRG bytes were loaded from the ROM before reset */
        goto Start;
    case 1:
        goto NonMaskableInterrupt;
    }


Start:
    /* sei */ // pretty standard 6502 type init here
    /* cld */
    smb_set(e, &e->a, (uint8_t)0b00010000); // init PPU control register 1
    smb_write(e, PPU_CTRL_REG1, e->a);
    smb_set(e, &e->x, (uint8_t)0xff); // reset stack pointer
    smb_set(e, &e->s, (uint8_t)e->x);

VBlank1: // wait two frames
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PPU_STATUS));
    if ((!e->n)) goto VBlank1;

VBlank2:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PPU_STATUS));
    if ((!e->n)) goto VBlank2;
    smb_set(e, &e->y, (uint8_t)ColdBootOffset); // load default cold boot pointer
    smb_set(e, &e->x, (uint8_t)0x05); // this is where we check for a warm boot

WBootCheck: // check each score digit in the top score
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(TopScoreDisplay + e->x)));
    smb_compare(e, e->a, 10); // to see if we have a valid digit
    if (e->c) goto ColdBoot;
    smb_dec(e, &e->x);
    if ((!e->n)) goto WBootCheck;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WarmBootValidation)); // second checkpoint, check to see if
    smb_compare(e, e->a, 0xa5); // another location has a specific value
    if ((!e->z)) goto ColdBoot;
    smb_set(e, &e->y, (uint8_t)WarmBootOffset); // if passed both, load warm boot pointer

ColdBoot: // clear memory using pointer in Y
    smb_push_ret(e, 0); goto InitializeMemory; Return_0:
    smb_write(e, (SND_DELTA_REG + 1), e->a); // reset delta counter load register
    smb_write(e, OperMode, e->a); // reset primary mode of operation
    smb_set(e, &e->a, (uint8_t)0xa5); // set warm boot flag
    smb_write(e, WarmBootValidation, e->a);
    smb_write(e, PseudoRandomBitReg, e->a); // set seed for pseudorandom register
    smb_set(e, &e->a, (uint8_t)0b00001111);
    smb_write(e, SND_MASTERCTRL_REG, e->a); // enable all sound channels except dmc
    smb_set(e, &e->a, (uint8_t)0b00000110);
    smb_write(e, PPU_CTRL_REG2, e->a); // turn off clipping for OAM and background
    smb_push_ret(e, 1); goto MoveAllSpritesOffscreen; Return_1:
    smb_push_ret(e, 2); goto InitializeNameTables; Return_2: // initialize both name tables
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)DisableScreenFlag, &tmp); smb_inc(e, p_tmp); } // set flag to disable screen output
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Mirror_PPU_CTRL_REG1));
    smb_or(e, &e->a, (uint8_t)0b10000000); // enable NMIs
    smb_push_ret(e, 3); goto WritePPUReg1; Return_3:

EndlessLoop: // endless loop, need I say more?
    if (0) goto EndlessLoop;
    return;

NonMaskableInterrupt:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Mirror_PPU_CTRL_REG1)); // disable NMIs in mirror reg
    smb_and(e, &e->a, (uint8_t)0b01111111); // save all other bits
    smb_write(e, Mirror_PPU_CTRL_REG1, e->a);
    smb_and(e, &e->a, (uint8_t)0b01111110); // alter name table address to be $2800
    smb_write(e, PPU_CTRL_REG1, e->a); // (essentially $2000) but save other bits
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Mirror_PPU_CTRL_REG2)); // disable OAM and background display by default
    smb_and(e, &e->a, (uint8_t)0b11100110);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)DisableScreenFlag)); // get screen disable flag
    if ((!e->z)) goto ScreenOff;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Mirror_PPU_CTRL_REG2)); // otherwise reenable bits and save them
    smb_or(e, &e->a, (uint8_t)0b00011110);

ScreenOff: // save bits for later but not in register at the moment
    smb_write(e, Mirror_PPU_CTRL_REG2, e->a);
    smb_and(e, &e->a, (uint8_t)0b11100111); // disable screen for now
    smb_write(e, PPU_CTRL_REG2, e->a);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)PPU_STATUS)); // reset flip-flop and reset scroll registers to zero
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_push_ret(e, 4); goto InitScroll; Return_4:
    smb_write(e, PPU_SPR_ADDR, e->a); // reset spr-ram address register
    smb_set(e, &e->a, (uint8_t)0x02); // perform spr-ram DMA access on $0200-$02ff
    smb_write(e, SPR_DMA, e->a);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer_AddrCtrl)); // load control for pointer to buffer contents
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(VRAM_AddrTable_Low + e->x))); // set indirect at $00 to pointer
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(VRAM_AddrTable_High + e->x)));
    smb_write(e, 0x01, e->a);
    smb_push_ret(e, 5); goto UpdateScreen; Return_5: // update screen with buffer contents
    smb_set(e, &e->y, (uint8_t)0x00);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer_AddrCtrl)); // check for usage of $0341
    smb_compare(e, e->x, 0x06);
    if ((!e->z)) goto InitBuffer;
    smb_inc(e, &e->y); // get offset based on usage

InitBuffer:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(VRAM_Buffer_Offset + e->y)));
    smb_set(e, &e->a, (uint8_t)0x00); // clear buffer header at last location
    smb_write(e, (VRAM_Buffer1_Offset + e->x), e->a);
    smb_write(e, (VRAM_Buffer1 + e->x), e->a);
    smb_write(e, VRAM_Buffer_AddrCtrl, e->a); // reinit address control to $0301
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Mirror_PPU_CTRL_REG2)); // copy mirror of $2001 to register
    smb_write(e, PPU_CTRL_REG2, e->a);
    smb_push_ret(e, 6); goto SoundEngine; Return_6: // play sound
    smb_push_ret(e, 7); goto ReadJoypads; Return_7: // read joypads
    smb_push_ret(e, 8); goto PauseRoutine; Return_8: // handle pause
    smb_push_ret(e, 9); goto UpdateTopScore; Return_9:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GamePauseStatus)); // check for pause status
    smb_shr(e, &e->a, 1);
    if (e->c) goto PauseSkip;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if master timer control not set, decrement
    if (e->z) goto DecTimers;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)TimerControl, &tmp); smb_dec(e, p_tmp); }
    if ((!e->z)) goto NoDecTimers;

DecTimers: // load end offset for end of frame timers
    smb_set(e, &e->x, (uint8_t)0x14);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)IntervalTimerControl, &tmp); smb_dec(e, p_tmp); } // decrement interval timer control,
    if ((!e->n)) goto DecTimersLoop;
    smb_set(e, &e->a, (uint8_t)0x14);
    smb_write(e, IntervalTimerControl, e->a); // if control for interval timers expired,
    smb_set(e, &e->x, (uint8_t)0x23); // interval timers will decrement along with frame timers

DecTimersLoop: // check current timer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Timers + e->x)));
    if (e->z) goto SkipExpTimer;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Timers + e->x), &tmp); smb_dec(e, p_tmp); } // otherwise decrement the current timer

SkipExpTimer: // move onto next timer
    smb_dec(e, &e->x);
    if ((!e->n)) goto DecTimersLoop;

NoDecTimers: // increment frame counter
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)FrameCounter, &tmp); smb_inc(e, p_tmp); }

PauseSkip:
    smb_set(e, &e->x, (uint8_t)0x00);
    smb_set(e, &e->y, (uint8_t)0x07);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PseudoRandomBitReg)); // get first memory location of LSFR bytes
    smb_and(e, &e->a, (uint8_t)0b00000010); // mask out all but d1
    smb_write(e, 0x00, e->a); // save here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PseudoRandomBitReg + 1))); // get second memory location
    smb_and(e, &e->a, (uint8_t)0b00000010); // mask out all but d1
    smb_xor(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // perform exclusive-OR on d1 from first and second bytes
    e->c = (uint8_t)0; // if neither or both are set, carry will be clear
    if (e->z) goto RotPRandomBit;
    e->c = (uint8_t)1; // if one or the other is set, carry will be set

RotPRandomBit: // rotate carry into d7, and rotate last bit into carry
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(PseudoRandomBitReg + e->x), &tmp); smb_ror(e, p_tmp); }
    smb_inc(e, &e->x); // increment to next byte
    smb_dec(e, &e->y); // decrement for loop
    if ((!e->z)) goto RotPRandomBit;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Sprite0HitDetectFlag)); // check for flag here
    if (e->z) goto SkipSprite0;

    if (0) goto Sprite0Clr;
Sprite0Clr: // wait for sprite 0 flag to clear, which will
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PPU_STATUS));
    smb_and(e, &e->a, (uint8_t)0b01000000); // not happen until vblank has ended
    if ((!e->z)) {
        /* $2002 alternates, so the next read is the other phase.
           Do not spin: a stuck bit would freeze the window. */
        smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PPU_STATUS));
        smb_and(e, &e->a, (uint8_t)0b01000000);
    }
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GamePauseStatus)); // if in pause mode, do not bother with sprites at all
    smb_shr(e, &e->a, 1);
    if (e->c) goto Sprite0Hit;
    smb_push_ret(e, 10); goto MoveSpritesOffscreen; Return_10:
    smb_push_ret(e, 11); goto SpriteShuffler; Return_11:

Sprite0Hit: // do sprite #0 hit detection
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PPU_STATUS));
    smb_and(e, &e->a, (uint8_t)0b01000000);
    if (e->z) {
        smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PPU_STATUS));
        smb_and(e, &e->a, (uint8_t)0b01000000);
    }
    smb_set(e, &e->y, (uint8_t)0x14); // small delay, to wait until we hit horizontal blank time

HBlankDelay:
    smb_dec(e, &e->y);
    if ((!e->z)) goto HBlankDelay;

SkipSprite0: // set scroll registers from variables
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)HorizontalScroll));
    smb_write(e, PPU_SCROLL_REG, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VerticalScroll));
    smb_write(e, PPU_SCROLL_REG, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Mirror_PPU_CTRL_REG1)); // load saved mirror of $2000
    smb_pha(e);
    smb_write(e, PPU_CTRL_REG1, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GamePauseStatus)); // if in pause mode, do not perform operation mode stuff
    smb_shr(e, &e->a, 1);
    if (e->c) goto SkipMainOper;
    smb_push_ret(e, 12); goto OperModeExecutionTree; Return_12: // otherwise do one of many, many possible subroutines

SkipMainOper: // reset flip-flop
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PPU_STATUS));
    smb_pla(e);
    smb_or(e, &e->a, (uint8_t)0b10000000); // reactivate NMIs
    smb_write(e, PPU_CTRL_REG1, e->a);
    return; // we are done until the next frame!

PauseRoutine:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode)); // are we in victory mode?
    smb_compare(e, e->a, VictoryModeValue); // if so, go ahead
    if (e->z) goto ChkPauseTimer;
    smb_compare(e, e->a, GameModeValue); // are we in game mode?
    if ((!e->z)) goto ExitPause;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode_Task)); // if we are in game mode, are we running game engine?
    smb_compare(e, e->a, 0x03);
    if ((!e->z)) goto ExitPause;

ChkPauseTimer: // check if pause timer is still counting down
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GamePauseTimer));
    if (e->z) goto ChkStart;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)GamePauseTimer, &tmp); smb_dec(e, p_tmp); } // if so, decrement and leave
    goto Return;

//------------------------------------------------------------------------

ChkStart: // check to see if start is pressed
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SavedJoypad1Bits));
    smb_and(e, &e->a, (uint8_t)Start_Button); // on controller 1
    if (e->z) goto ClrPauseTimer;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GamePauseStatus)); // check to see if timer flag is set
    smb_and(e, &e->a, (uint8_t)0b10000000); // and if so, do not reset timer (residual,
    if ((!e->z)) goto ExitPause;
    smb_set(e, &e->a, (uint8_t)0x2b); // set pause timer
    smb_write(e, GamePauseTimer, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GamePauseStatus));
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_inc(e, &e->y); // set pause sfx queue for next pause mode
    smb_write(e, PauseSoundQueue, e->y);
    smb_xor(e, &e->a, (uint8_t)0b00000001); // invert d0 and set d7
    smb_or(e, &e->a, (uint8_t)0b10000000);
    if ((!e->z)) goto SetPause;

ClrPauseTimer: // clear timer flag if timer is at zero and start button
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GamePauseStatus));
    smb_and(e, &e->a, (uint8_t)0b01111111); // is not pressed

SetPause:
    smb_write(e, GamePauseStatus, e->a);

ExitPause:
    goto Return;

//------------------------------------------------------------------------

SpriteShuffler:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType)); // load level type, likely residual code
    smb_set(e, &e->a, (uint8_t)0x28); // load preset value which will put it at
    smb_write(e, 0x00, e->a); // sprite #10
    smb_set(e, &e->x, (uint8_t)0x0e); // start at the end of OAM data offsets

ShuffleLoop: // check for offset value against
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprDataOffset + e->x)));
    smb_compare(e, e->a, smb_read(e, (uint16_t)0x00)); // the preset value
    if ((!e->c)) goto NextSprOffset;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SprShuffleAmtOffset)); // get current offset to preset value we want to add
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprShuffleAmt + e->y))); // get shuffle amount, add to current sprite offset
    if ((!e->c)) goto StrSprOffset;
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // otherwise add preset value $28 to offset

StrSprOffset: // store new offset here or old one if branched to here
    smb_write(e, (SprDataOffset + e->x), e->a);

NextSprOffset: // move backwards to next one
    smb_dec(e, &e->x);
    if ((!e->n)) goto ShuffleLoop;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)SprShuffleAmtOffset)); // load offset
    smb_inc(e, &e->x);
    smb_compare(e, e->x, 0x03); // check if offset + 1 goes to 3
    if ((!e->z)) goto SetAmtOffset;
    smb_set(e, &e->x, (uint8_t)0x00); // otherwise, init to 0

SetAmtOffset:
    smb_write(e, SprShuffleAmtOffset, e->x);
    smb_set(e, &e->x, (uint8_t)0x08); // load offsets for values and storage
    smb_set(e, &e->y, (uint8_t)0x02);

SetMiscOffset: // load one of three OAM data offsets
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((SprDataOffset + 5) + e->y)));
    smb_write(e, ((Misc_SprDataOffset - 2) + e->x), e->a); // store first one unmodified, but
    e->c = (uint8_t)0; // add eight to the second and eight
    smb_add(e, &e->a, (uint8_t)0x08); // more to the third one
    smb_write(e, ((Misc_SprDataOffset - 1) + e->x), e->a); // note that due to the way X is set up,
    e->c = (uint8_t)0; // this code loads into the misc sprite offsets
    smb_add(e, &e->a, (uint8_t)0x08);
    smb_write(e, (Misc_SprDataOffset + e->x), e->a);
    smb_dec(e, &e->x);
    smb_dec(e, &e->x);
    smb_dec(e, &e->x);
    smb_dec(e, &e->y);
    if ((!e->n)) goto SetMiscOffset;
    goto Return;

//------------------------------------------------------------------------

OperModeExecutionTree:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode)); // this is the heart of the entire program,
    switch (e->a)
    {
    case 0:
        goto TitleScreenMode;
    case 1:
        goto GameMode;
    case 2:
        goto VictoryMode;
    case 3:
        goto GameOverMode;
    } // most of what goes on starts here

MoveAllSpritesOffscreen:
    smb_set(e, &e->y, (uint8_t)0x00); // this routine moves all sprites off the screen
    goto Skip_0;

MoveSpritesOffscreen:
    smb_set(e, &e->y, (uint8_t)0x04); // this routine moves all but sprite 0
Skip_0:
    smb_set(e, &e->a, (uint8_t)0xf8); // off the screen

SprInitLoop: // write 248 into OAM data's Y coordinate
    smb_write(e, (Sprite_Y_Position + e->y), e->a);
    smb_inc(e, &e->y); // which will move it off the screen
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    if ((!e->z)) goto SprInitLoop;
    goto Return;

//------------------------------------------------------------------------

TitleScreenMode:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode_Task));
    switch (e->a)
    {
    case 0:
        goto InitializeGame;
    case 1:
        goto ScreenRoutines;
    case 2:
        goto PrimaryGameSetup;
    case 3:
        goto GameMenuRoutine;
    }

GameMenuRoutine:
    smb_set(e, &e->y, (uint8_t)0x00);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SavedJoypad1Bits)); // check to see if either player pressed
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SavedJoypad2Bits)); // only the start button (either joypad)
    smb_compare(e, e->a, Start_Button);
    if (e->z) goto StartGame;
    smb_compare(e, e->a, (A_Button + Start_Button)); // check to see if A + start was pressed
    if ((!e->z)) goto ChkSelect;

StartGame: // if either start or A + start, execute here
    goto ChkContinue;

ChkSelect: // check to see if the select button was pressed
    smb_compare(e, e->a, Select_Button);
    if (e->z) goto SelectBLogic;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)DemoTimer)); // otherwise check demo timer
    if ((!e->z)) goto ChkWorldSel;
    smb_write(e, SelectTimer, e->a); // set controller bits here if running demo
    smb_push_ret(e, 13); goto DemoEngine; Return_13: // run through the demo actions
    if (e->c) goto ResetTitle;
    goto RunDemo; // otherwise, run game engine for demo

ChkWorldSel: // check to see if world selection has been enabled
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)WorldSelectEnableFlag));
    if (e->z) goto NullJoypad;
    smb_compare(e, e->a, B_Button); // if so, check to see if the B button was pressed
    if ((!e->z)) goto NullJoypad;
    smb_inc(e, &e->y); // if so, increment Y and execute same code as select

SelectBLogic: // if select or B pressed, check demo timer one last time
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)DemoTimer));
    if (e->z) goto ResetTitle;
    smb_set(e, &e->a, (uint8_t)0x18); // otherwise reset demo timer
    smb_write(e, DemoTimer, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SelectTimer)); // check select/B button timer
    if ((!e->z)) goto NullJoypad;
    smb_set(e, &e->a, (uint8_t)0x10); // otherwise reset select button timer
    smb_write(e, SelectTimer, e->a);
    smb_compare(e, e->y, 0x01); // was the B button pressed earlier?  if so, branch
    if (e->z) goto IncWorldSel;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)NumberOfPlayers)); // if no, must have been the select button, therefore
    smb_xor(e, &e->a, (uint8_t)0b00000001); // change number of players and draw icon accordingly
    smb_write(e, NumberOfPlayers, e->a);
    smb_push_ret(e, 14); goto DrawMushroomIcon; Return_14:
    goto NullJoypad;

IncWorldSel: // increment world select number
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)WorldSelectNumber));
    smb_inc(e, &e->x);
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_and(e, &e->a, (uint8_t)0b00000111); // mask out higher bits
    smb_write(e, WorldSelectNumber, e->a); // store as current world select number
    smb_push_ret(e, 15); goto GoContinue; Return_15:

UpdateShroom: // write template for world select in vram buffer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(WSelectBufferTemplate + e->x)));
    smb_write(e, ((VRAM_Buffer1 - 1) + e->x), e->a); // do this until all bytes are written
    smb_inc(e, &e->x);
    smb_compare(e, e->x, 0x06);
    if (e->n) goto UpdateShroom;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // get world number from variable and increment for
    smb_inc(e, &e->y); // proper display, and put in blank byte before
    smb_write(e, (VRAM_Buffer1 + 3), e->y); // null terminator

NullJoypad: // clear joypad bits for player 1
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, SavedJoypad1Bits, e->a);

RunDemo: // run game engine
    smb_push_ret(e, 16); goto GameCoreRoutine; Return_16:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine)); // check to see if we're running lose life routine
    smb_compare(e, e->a, 0x06);
    if ((!e->z)) goto ExitMenu;

ResetTitle: // reset game modes, disable
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, OperMode, e->a); // sprite 0 check and disable
    smb_write(e, OperMode_Task, e->a); // screen output
    smb_write(e, Sprite0HitDetectFlag, e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)DisableScreenFlag, &tmp); smb_inc(e, p_tmp); }
    goto Return;

//------------------------------------------------------------------------

ChkContinue: // if timer for demo has expired, reset modes
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)DemoTimer));
    if (e->z) goto ResetTitle;
    smb_shl(e, &e->a, 1); // check to see if A button was also pushed
    if ((!e->c)) goto StartWorld1;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ContinueWorld)); // load previously saved world number for secret
    smb_push_ret(e, 17); goto GoContinue; Return_17: // continue function when pressing A + start

StartWorld1:
    smb_push_ret(e, 18); goto LoadAreaPointer; Return_18:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Hidden1UpFlag, &tmp); smb_inc(e, p_tmp); } // set 1-up box flag for both players
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)OffScr_Hidden1UpFlag, &tmp); smb_inc(e, p_tmp); }
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)FetchNewGameTimerFlag, &tmp); smb_inc(e, p_tmp); } // set fetch new game timer flag
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)OperMode, &tmp); smb_inc(e, p_tmp); } // set next game mode
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldSelectEnableFlag)); // if world select flag is on, then primary
    smb_write(e, PrimaryHardMode, e->a); // hard mode must be on as well
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, OperMode_Task, e->a); // set game mode here, and clear demo timer
    smb_write(e, DemoTimer, e->a);
    smb_set(e, &e->x, (uint8_t)0x17);
    smb_set(e, &e->a, (uint8_t)0x00);

InitScores: // clear player scores and coin displays
    smb_write(e, (ScoreAndCoinDisplay + e->x), e->a);
    smb_dec(e, &e->x);
    if ((!e->n)) goto InitScores;

ExitMenu:
    goto Return;

//------------------------------------------------------------------------

GoContinue: // start both players at the first area
    smb_write(e, WorldNumber, e->a);
    smb_write(e, OffScr_WorldNumber, e->a); // of the previously saved world number
    smb_set(e, &e->x, (uint8_t)0x00); // note that on power-up using this function
    smb_write(e, AreaNumber, e->x); // will make no difference
    smb_write(e, OffScr_AreaNumber, e->x);
    goto Return;

//------------------------------------------------------------------------

DrawMushroomIcon:
    smb_set(e, &e->y, (uint8_t)0x07); // read eight bytes to be read by transfer routine

IconDataRead: // note that the default position is set for a
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MushroomIconData + e->y)));
    smb_write(e, ((VRAM_Buffer1 - 1) + e->y), e->a); // 1-player game
    smb_dec(e, &e->y);
    if ((!e->n)) goto IconDataRead;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)NumberOfPlayers)); // check number of players
    if (e->z) goto ExitIcon;
    smb_set(e, &e->a, (uint8_t)0x24); // otherwise, load blank tile in 1-player position
    smb_write(e, (VRAM_Buffer1 + 3), e->a);
    smb_set(e, &e->a, (uint8_t)0xce); // then load shroom icon tile in 2-player position
    smb_write(e, (VRAM_Buffer1 + 5), e->a);

ExitIcon:
    goto Return;

//------------------------------------------------------------------------

DemoEngine:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)DemoAction)); // load current demo action
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)DemoActionTimer)); // load current action timer
    if ((!e->z)) goto DoAction;
    smb_inc(e, &e->x);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)DemoAction, &tmp); smb_inc(e, p_tmp); } // if expired, increment action, X, and
    e->c = (uint8_t)1; // set carry by default for demo over
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((DemoTimingData - 1) + e->x))); // get next timer
    smb_write(e, DemoActionTimer, e->a); // store as current timer
    if (e->z) goto DemoOver;

DoAction: // get and perform action (current or next)
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((DemoActionData - 1) + e->x)));
    smb_write(e, SavedJoypad1Bits, e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)DemoActionTimer, &tmp); smb_dec(e, p_tmp); } // decrement action timer
    e->c = (uint8_t)0; // clear carry if demo still going

DemoOver:
    goto Return;

//------------------------------------------------------------------------

VictoryMode:
    smb_push_ret(e, 19); goto VictoryModeSubroutines; Return_19: // run victory mode subroutines
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode_Task)); // get current task of victory mode
    if (e->z) goto AutoPlayer;
    smb_set(e, &e->x, (uint8_t)0x00);
    smb_write(e, ObjectOffset, e->x); // otherwise reset enemy object offset
    smb_push_ret(e, 20); goto EnemiesAndLoopsCore; Return_20: // and run enemy code

AutoPlayer: // get player's relative coordinates
    smb_push_ret(e, 21); goto RelativePlayerPosition; Return_21:
    goto PlayerGfxHandler; // draw the player, then leave

VictoryModeSubroutines:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode_Task));
    switch (e->a)
    {
    case 0:
        goto BridgeCollapse;
    case 1:
        goto SetupVictoryMode;
    case 2:
        goto PlayerVictoryWalk;
    case 3:
        goto PrintVictoryMessages;
    case 4:
        goto PlayerEndWorld;
    }

SetupVictoryMode:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ScreenRight_PageLoc)); // get page location of right side of screen
    smb_inc(e, &e->x); // increment to next page
    smb_write(e, DestinationPageLoc, e->x); // store here
    smb_set(e, &e->a, (uint8_t)EndOfCastleMusic);
    smb_write(e, EventMusicQueue, e->a); // play win castle music
    goto IncModeTask_B; // jump to set next major task in victory mode

PlayerVictoryWalk:
    smb_set(e, &e->y, (uint8_t)0x00); // set value here to not walk player by default
    smb_write(e, VictoryWalkControl, e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc)); // get player's page location
    smb_compare(e, e->a, smb_read(e, (uint16_t)DestinationPageLoc)); // compare with destination page location
    if ((!e->z)) goto PerformWalk;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // otherwise get player's horizontal position
    smb_compare(e, e->a, 0x60); // compare with preset horizontal position
    if (e->c) goto DontWalk;

PerformWalk: // otherwise increment value and Y
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)VictoryWalkControl, &tmp); smb_inc(e, p_tmp); }
    smb_inc(e, &e->y); // note Y will be used to walk the player

DontWalk: // put contents of Y in A and
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_push_ret(e, 22); goto AutoControlPlayer; Return_22: // use A to move player to the right or not
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_PageLoc)); // check page location of left side of screen
    smb_compare(e, e->a, smb_read(e, (uint16_t)DestinationPageLoc)); // against set value here
    if (e->z) goto ExitVWalk;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScrollFractional));
    e->c = (uint8_t)0; // do fixed point math on fractional part of scroll
    smb_add(e, &e->a, (uint8_t)0x80);
    smb_write(e, ScrollFractional, e->a); // save fractional movement amount
    smb_set(e, &e->a, (uint8_t)0x01); // set 1 pixel per frame
    smb_add(e, &e->a, (uint8_t)0x00); // add carry from previous addition
    smb_set(e, &e->y, (uint8_t)e->a); // use as scroll amount
    smb_push_ret(e, 23); goto ScrollScreen; Return_23: // do sub to scroll the screen
    smb_push_ret(e, 24); goto UpdScrollVar; Return_24: // do another sub to update screen and scroll variables
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)VictoryWalkControl, &tmp); smb_inc(e, p_tmp); } // increment value to stay in this routine

ExitVWalk: // load value set here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VictoryWalkControl));
    if (e->z) goto IncModeTask_A;
    goto Return; // otherwise leave

//------------------------------------------------------------------------

PrintVictoryMessages:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SecondaryMsgCounter)); // load secondary message counter
    if ((!e->z)) goto IncMsgCounter;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PrimaryMsgCounter)); // otherwise load primary message counter
    if (e->z) goto ThankPlayer;
    smb_compare(e, e->a, 0x09); // if at 9 or above, branch elsewhere (this comparison
    if (e->c) goto IncMsgCounter;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // check world number
    smb_compare(e, e->y, World8);
    if ((!e->z)) goto MRetainerMsg;
    smb_compare(e, e->a, 0x03); // check primary message counter again
    if ((!e->c)) goto IncMsgCounter;
    smb_sub(e, &e->a, (uint8_t)0x01); // otherwise subtract one
    goto ThankPlayer; // and skip to next part

MRetainerMsg: // check primary message counter
    smb_compare(e, e->a, 0x02);
    if ((!e->c)) goto IncMsgCounter;

ThankPlayer: // put primary message counter into Y
    smb_set(e, &e->y, (uint8_t)e->a);
    if ((!e->z)) goto SecondPartMsg;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPlayer)); // otherwise get player currently on the screen
    if (e->z) goto EvalForMusic;
    smb_inc(e, &e->y); // otherwise increment Y once for luigi and
    if ((!e->z)) goto EvalForMusic;

SecondPartMsg: // increment Y to do world 8's message
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber));
    smb_compare(e, e->a, World8); // check world number
    if (e->z) goto EvalForMusic;
    smb_dec(e, &e->y); // otherwise decrement Y for world 1-7's message
    smb_compare(e, e->y, 0x04); // if counter at 4 (world 1-7 only)
    if (e->c) goto SetEndTimer;
    smb_compare(e, e->y, 0x03); // if counter at 3 (world 1-7 only)
    if (e->c) goto IncMsgCounter;

EvalForMusic: // if counter not yet at 3 (world 8 only), branch
    smb_compare(e, e->y, 0x03);
    if ((!e->z)) goto PrintMsg;
    smb_set(e, &e->a, (uint8_t)VictoryMusic); // reach this code if counter = 0, and will always branch)
    smb_write(e, EventMusicQueue, e->a); // otherwise load victory music first (world 8 only)

PrintMsg: // put primary message counter in A
    smb_set(e, &e->a, (uint8_t)e->y);
    e->c = (uint8_t)0; // add $0c or 12 to counter thus giving an appropriate value,
    smb_add(e, &e->a, (uint8_t)0x0c); // ($0c-$0d = first), ($0e = world 1-7's), ($0f-$12 = world 8's)
    smb_write(e, VRAM_Buffer_AddrCtrl, e->a); // write message counter to vram address controller

IncMsgCounter:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SecondaryMsgCounter));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x04); // add four to secondary message counter
    smb_write(e, SecondaryMsgCounter, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PrimaryMsgCounter));
    smb_add(e, &e->a, (uint8_t)0x00); // add carry to primary message counter
    smb_write(e, PrimaryMsgCounter, e->a);
    smb_compare(e, e->a, 0x07); // check primary counter one more time

SetEndTimer: // if not reached value yet, branch to leave
    if ((!e->c)) goto ExitMsgs;
    smb_set(e, &e->a, (uint8_t)0x06);
    smb_write(e, WorldEndTimer, e->a); // otherwise set world end timer

IncModeTask_A: // move onto next task in mode
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)OperMode_Task, &tmp); smb_inc(e, p_tmp); }

ExitMsgs: // leave
    goto Return;

//------------------------------------------------------------------------

PlayerEndWorld:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldEndTimer)); // check to see if world end timer expired
    if ((!e->z)) goto EndExitOne;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // check world number
    smb_compare(e, e->y, World8); // if on world 8, player is done with game,
    if (e->c) goto EndChkBButton;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, AreaNumber, e->a); // otherwise initialize area number used as offset
    smb_write(e, LevelNumber, e->a); // and level number control to start at area 1
    smb_write(e, OperMode_Task, e->a); // initialize secondary mode of operation
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)WorldNumber, &tmp); smb_inc(e, p_tmp); } // increment world number to move onto the next world
    smb_push_ret(e, 25); goto LoadAreaPointer; Return_25: // get area address offset for the next area
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)FetchNewGameTimerFlag, &tmp); smb_inc(e, p_tmp); } // set flag to load game timer from header
    smb_set(e, &e->a, (uint8_t)GameModeValue);
    smb_write(e, OperMode, e->a); // set mode of operation to game mode

EndExitOne: // and leave
    goto Return;

//------------------------------------------------------------------------

EndChkBButton:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SavedJoypad1Bits));
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SavedJoypad2Bits)); // check to see if B button was pressed on
    smb_and(e, &e->a, (uint8_t)B_Button); // either controller
    if (e->z) goto EndExitTwo;
    smb_set(e, &e->a, (uint8_t)0x01); // otherwise set world selection flag
    smb_write(e, WorldSelectEnableFlag, e->a);
    smb_set(e, &e->a, (uint8_t)0xff); // remove onscreen player's lives
    smb_write(e, NumberofLives, e->a);
    smb_push_ret(e, 26); goto TerminateGame; Return_26: // do sub to continue other player or end game

EndExitTwo: // leave
    goto Return;

//------------------------------------------------------------------------

FloateyNumbersRoutine:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FloateyNum_Control + e->x))); // load control for floatey number
    if (e->z) goto EndExitOne;
    smb_compare(e, e->a, 0x0b); // if less than $0b, branch
    if ((!e->c)) goto ChkNumTimer;
    smb_set(e, &e->a, (uint8_t)0x0b); // otherwise set to $0b, thus keeping
    smb_write(e, (FloateyNum_Control + e->x), e->a); // it in range

ChkNumTimer: // use as Y
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FloateyNum_Timer + e->x))); // check value here
    if ((!e->z)) goto DecNumTimer;
    smb_write(e, (FloateyNum_Control + e->x), e->a); // initialize floatey number control and leave
    goto Return;

//------------------------------------------------------------------------

DecNumTimer: // decrement value here
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(FloateyNum_Timer + e->x), &tmp); smb_dec(e, p_tmp); }
    smb_compare(e, e->a, 0x2b); // if not reached a certain point, branch
    if ((!e->z)) goto ChkTallEnemy;
    smb_compare(e, e->y, 0x0b); // check offset for $0b
    if ((!e->z)) goto LoadNumTiles;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)NumberofLives, &tmp); smb_inc(e, p_tmp); } // give player one extra life (1-up)
    smb_set(e, &e->a, (uint8_t)Sfx_ExtraLife);
    smb_write(e, Square2SoundQueue, e->a); // and play the 1-up sound

LoadNumTiles: // load point value here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ScoreUpdateData + e->y)));
    smb_shr(e, &e->a, 1); // move high nybble to low
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_set(e, &e->x, (uint8_t)e->a); // use as X offset, essentially the digit
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ScoreUpdateData + e->y))); // load again and this time
    smb_and(e, &e->a, (uint8_t)0b00001111); // mask out the high nybble
    smb_write(e, (DigitModifier + e->x), e->a); // store as amount to add to the digit
    smb_push_ret(e, 27); goto AddToScore; Return_27: // update the score accordingly

ChkTallEnemy: // get OAM data offset for enemy object
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x)));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // get enemy object identifier
    smb_compare(e, e->a, Spiny);
    if (e->z) goto FloateyPart;
    smb_compare(e, e->a, PiranhaPlant);
    if (e->z) goto FloateyPart;
    smb_compare(e, e->a, HammerBro);
    if (e->z) goto GetAltOffset;
    smb_compare(e, e->a, GreyCheepCheep);
    if (e->z) goto FloateyPart;
    smb_compare(e, e->a, RedCheepCheep);
    if (e->z) goto FloateyPart;
    smb_compare(e, e->a, TallEnemy);
    if (e->c) goto GetAltOffset;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_compare(e, e->a, 0x02); // if enemy state defeated or otherwise
    if (e->c) goto FloateyPart;

GetAltOffset: // load some kind of control bit
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)SprDataOffset_Ctrl));
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Alt_SprDataOffset + e->x))); // get alternate OAM data offset
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object offset again

FloateyPart: // get vertical coordinate for
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FloateyNum_Y_Pos + e->x)));
    smb_compare(e, e->a, 0x18); // floatey number, if coordinate in the
    if ((!e->c)) goto SetupNumSpr;
    smb_sub(e, &e->a, (uint8_t)0x01);
    smb_write(e, (FloateyNum_Y_Pos + e->x), e->a); // otherwise subtract one and store as new

SetupNumSpr: // get vertical coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FloateyNum_Y_Pos + e->x)));
    smb_sub(e, &e->a, (uint8_t)0x08); // subtract eight and dump into the
    smb_push_ret(e, 28); goto DumpTwoSpr; Return_28: // left and right sprite's Y coordinates
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FloateyNum_X_Pos + e->x))); // get horizontal coordinate
    smb_write(e, (Sprite_X_Position + e->y), e->a); // store into X coordinate of left sprite
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // add eight pixels and store into X
    smb_write(e, ((Sprite_X_Position + 4) + e->y), e->a); // coordinate of right sprite
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, (Sprite_Attributes + e->y), e->a); // set palette control in attribute bytes
    smb_write(e, ((Sprite_Attributes + 4) + e->y), e->a); // of left and right sprites
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FloateyNum_Control + e->x)));
    smb_shl(e, &e->a, 1); // multiply our floatey number control by 2
    smb_set(e, &e->x, (uint8_t)e->a); // and use as offset for look-up table
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FloateyNumTileData + e->x)));
    smb_write(e, (Sprite_Tilenumber + e->y), e->a); // display first half of number of points
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((FloateyNumTileData + 1) + e->x)));
    smb_write(e, ((Sprite_Tilenumber + 4) + e->y), e->a); // display the second half
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object offset and leave
    goto Return;

//------------------------------------------------------------------------

ScreenRoutines:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenRoutineTask)); // run one of the following subroutines
    switch (e->a)
    {
    case 0:
        goto InitScreen;
    case 1:
        goto SetupIntermediate;
    case 2:
        goto WriteTopStatusLine;
    case 3:
        goto WriteBottomStatusLine;
    case 4:
        goto DisplayTimeUp;
    case 5:
        goto ResetSpritesAndScreenTimer;
    case 6:
        goto DisplayIntermediate;
    case 7:
        goto ResetSpritesAndScreenTimer;
    case 8:
        goto AreaParserTaskControl;
    case 9:
        goto GetAreaPalette;
    case 10:
        goto GetBackgroundColor;
    case 11:
        goto GetAlternatePalette1;
    case 12:
        goto DrawTitleScreen;
    case 13:
        goto ClearBuffersDrawIcon;
    case 14:
        goto WriteTopScore;
    }

InitScreen:
    smb_push_ret(e, 29); goto MoveAllSpritesOffscreen; Return_29: // initialize all sprites including sprite #0
    smb_push_ret(e, 30); goto InitializeNameTables; Return_30: // and erase both name and attribute tables
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode));
    if (e->z) goto NextSubtask;
    smb_set(e, &e->x, (uint8_t)0x03); // into buffer pointer
    goto SetVRAMAddr_A;

SetupIntermediate:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BackgroundColorCtrl)); // save current background color control
    smb_pha(e); // and player status to stack
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerStatus));
    smb_pha(e);
    smb_set(e, &e->a, (uint8_t)0x00); // set background color to black
    smb_write(e, PlayerStatus, e->a); // and player status to not fiery
    smb_set(e, &e->a, (uint8_t)0x02); // this is the ONLY time background color control
    smb_write(e, BackgroundColorCtrl, e->a); // is set to less than 4
    smb_push_ret(e, 31); goto GetPlayerColors; Return_31:
    smb_pla(e); // we only execute this routine for
    smb_write(e, PlayerStatus, e->a); // the intermediate lives display
    smb_pla(e); // and once we're done, we return bg
    smb_write(e, BackgroundColorCtrl, e->a); // color ctrl and player status from stack
    goto IncSubtask; // then move onto the next task

GetAreaPalette:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType)); // select appropriate palette to load
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(AreaPalette + e->y))); // based on area type

SetVRAMAddr_A: // store offset into buffer control
    smb_write(e, VRAM_Buffer_AddrCtrl, e->x);

NextSubtask: // move onto next task
    goto IncSubtask;

GetBackgroundColor:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)BackgroundColorCtrl)); // check background color control
    if (e->z) goto NoBGColor;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((BGColorCtrl_Addr - 4) + e->y))); // put appropriate palette into vram
    smb_write(e, VRAM_Buffer_AddrCtrl, e->a); // note that if set to 5-7, $0301 will not be read

NoBGColor: // increment to next subtask and plod on through
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)ScreenRoutineTask, &tmp); smb_inc(e, p_tmp); }

GetPlayerColors:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset)); // get current buffer offset
    smb_set(e, &e->y, (uint8_t)0x00);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPlayer)); // check which player is on the screen
    if (e->z) goto ChkFiery;
    smb_set(e, &e->y, (uint8_t)0x04); // load offset for luigi

ChkFiery: // check player status
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerStatus));
    smb_compare(e, e->a, 0x02);
    if ((!e->z)) goto StartClrGet;
    smb_set(e, &e->y, (uint8_t)0x08);

StartClrGet: // do four colors
    smb_set(e, &e->a, (uint8_t)0x03);
    smb_write(e, 0x00, e->a);

ClrGetLoop: // fetch player colors and store them
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerColors + e->y)));
    smb_write(e, ((VRAM_Buffer1 + 3) + e->x), e->a); // in the buffer
    smb_inc(e, &e->y);
    smb_inc(e, &e->x);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_dec(e, p_tmp); }
    if ((!e->n)) goto ClrGetLoop;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset)); // load original offset from before
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)BackgroundColorCtrl)); // if this value is four or greater, it will be set
    if ((!e->z)) goto SetBGColor;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType)); // otherwise use area type bits from area offset as offset

SetBGColor: // to background color instead
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BackgroundColors + e->y)));
    smb_write(e, ((VRAM_Buffer1 + 3) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x3f); // set for sprite palette address
    smb_write(e, (VRAM_Buffer1 + e->x), e->a); // save to buffer
    smb_set(e, &e->a, (uint8_t)0x10);
    smb_write(e, ((VRAM_Buffer1 + 1) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x04); // write length byte to buffer
    smb_write(e, ((VRAM_Buffer1 + 2) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x00); // now the null terminator
    smb_write(e, ((VRAM_Buffer1 + 7) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)e->x); // move the buffer pointer ahead 7 bytes
    e->c = (uint8_t)0; // in case we want to write anything else later
    smb_add(e, &e->a, (uint8_t)0x07);

SetVRAMOffset: // store as new vram buffer offset
    smb_write(e, VRAM_Buffer1_Offset, e->a);
    goto Return;

//------------------------------------------------------------------------

GetAlternatePalette1:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaStyle)); // check for mushroom level style
    smb_compare(e, e->a, 0x01);
    if ((!e->z)) goto NoAltPal;
    smb_set(e, &e->a, (uint8_t)0x0b); // if found, load appropriate palette

SetVRAMAddr_B:
    smb_write(e, VRAM_Buffer_AddrCtrl, e->a);

NoAltPal: // now onto the next task
    goto IncSubtask;

WriteTopStatusLine:
    smb_set(e, &e->a, (uint8_t)0x00); // select main status bar
    smb_push_ret(e, 32); goto WriteGameText; Return_32: // output it
    goto IncSubtask; // onto the next task

WriteBottomStatusLine:
    smb_push_ret(e, 33); goto GetSBNybbles; Return_33: // write player's score and coin tally to screen
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset));
    smb_set(e, &e->a, (uint8_t)0x20); // write address for world-area number on screen
    smb_write(e, (VRAM_Buffer1 + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x73);
    smb_write(e, ((VRAM_Buffer1 + 1) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x03); // write length for it
    smb_write(e, ((VRAM_Buffer1 + 2) + e->x), e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // first the world number
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_write(e, ((VRAM_Buffer1 + 3) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x28); // next the dash
    smb_write(e, ((VRAM_Buffer1 + 4) + e->x), e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)LevelNumber)); // next the level number
    smb_inc(e, &e->y); // increment for proper number display
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_write(e, ((VRAM_Buffer1 + 5) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x00); // put null terminator on
    smb_write(e, ((VRAM_Buffer1 + 6) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)e->x); // move the buffer offset up by 6 bytes
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x06);
    smb_write(e, VRAM_Buffer1_Offset, e->a);
    goto IncSubtask;

DisplayTimeUp:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameTimerExpiredFlag)); // if game timer not expired, increment task
    if (e->z) goto NoTimeUp;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, GameTimerExpiredFlag, e->a); // reset timer expiration flag
    smb_set(e, &e->a, (uint8_t)0x02); // output time-up screen to buffer
    goto OutputInter;

NoTimeUp: // increment control task 2 tasks forward
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)ScreenRoutineTask, &tmp); smb_inc(e, p_tmp); }
    goto IncSubtask;

DisplayIntermediate:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode)); // check primary mode of operation
    if (e->z) goto NoInter;
    smb_compare(e, e->a, GameOverModeValue); // are we in game over mode?
    if (e->z) goto GameOverInter;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AltEntranceControl)); // otherwise check for mode of alternate entry
    if ((!e->z)) goto NoInter;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType)); // check if we are on castle level
    smb_compare(e, e->y, 0x03); // and if so, branch (possibly residual)
    if (e->z) goto PlayerInter;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)DisableIntermediate)); // if this flag is set, skip intermediate lives display
    if ((!e->z)) goto NoInter;

PlayerInter: // put player in appropriate place for
    smb_push_ret(e, 34); goto DrawPlayer_Intermediate; Return_34:
    smb_set(e, &e->a, (uint8_t)0x01); // lives display, then output lives display to buffer

OutputInter:
    smb_push_ret(e, 35); goto WriteGameText; Return_35:
    smb_push_ret(e, 36); goto ResetScreenTimer; Return_36:
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, DisableScreenFlag, e->a); // reenable screen output
    goto Return;

//------------------------------------------------------------------------

GameOverInter: // set screen timer
    smb_set(e, &e->a, (uint8_t)0x12);
    smb_write(e, ScreenTimer, e->a);
    smb_set(e, &e->a, (uint8_t)0x03); // output game over screen to buffer
    smb_push_ret(e, 37); goto WriteGameText; Return_37:
    goto IncModeTask_B;

NoInter: // set for specific task and leave
    smb_set(e, &e->a, (uint8_t)0x08);
    smb_write(e, ScreenRoutineTask, e->a);
    goto Return;

//------------------------------------------------------------------------

AreaParserTaskControl:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)DisableScreenFlag, &tmp); smb_inc(e, p_tmp); } // turn off screen

TaskLoop: // render column set of current area
    smb_push_ret(e, 38); goto AreaParserTaskHandler; Return_38:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaParserTaskNum)); // check number of tasks
    if ((!e->z)) goto TaskLoop;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)ColumnSets, &tmp); smb_dec(e, p_tmp); } // do we need to render more column sets?
    if ((!e->n)) goto OutputCol;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)ScreenRoutineTask, &tmp); smb_inc(e, p_tmp); } // if not, move on to the next task

OutputCol: // set vram buffer to output rendered column set
    smb_set(e, &e->a, (uint8_t)0x06);
    smb_write(e, VRAM_Buffer_AddrCtrl, e->a); // on next NMI
    goto Return;

//------------------------------------------------------------------------

DrawTitleScreen:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode)); // are we in title screen mode?
    if ((!e->z)) goto IncModeTask_B;
    smb_set(e, &e->a, (uint8_t)HIBYTE(TitleScreenDataOffset)); // load address $1ec0 into
    smb_write(e, PPU_ADDRESS, e->a); // the vram address register
    smb_set(e, &e->a, (uint8_t)LOBYTE(TitleScreenDataOffset));
    smb_write(e, PPU_ADDRESS, e->a);
    smb_set(e, &e->a, (uint8_t)0x03); // put address $0300 into
    smb_write(e, 0x01, e->a); // the indirect at $00
    smb_set(e, &e->y, (uint8_t)0x00);
    smb_write(e, 0x00, e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PPU_DATA)); // do one garbage read

OutputTScr: // get title screen from chr-rom
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PPU_DATA));
    smb_write(e, (smb_w(e, (uint16_t)0x00) + e->y), e->a); // store 256 bytes into buffer
    smb_inc(e, &e->y);
    if ((!e->z)) goto ChkHiByte;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x01, &tmp); smb_inc(e, p_tmp); } // otherwise increment high byte of indirect

ChkHiByte: // check high byte?
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01));
    smb_compare(e, e->a, 0x04); // at $0400?
    if ((!e->z)) goto OutputTScr;
    smb_compare(e, e->y, 0x3a); // check if offset points past end of data
    if ((!e->c)) goto OutputTScr;
    smb_set(e, &e->a, (uint8_t)0x05); // set buffer transfer control to $0300,
    goto SetVRAMAddr_B; // increment task and exit

ClearBuffersDrawIcon:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode)); // check game mode
    if ((!e->z)) goto IncModeTask_B;
    smb_set(e, &e->x, (uint8_t)0x00); // otherwise, clear buffer space

TScrClear:
    smb_write(e, ((VRAM_Buffer1 - 1) + e->x), e->a);
    smb_write(e, (((VRAM_Buffer1 - 1) + 0x100) + e->x), e->a);
    smb_dec(e, &e->x);
    if ((!e->z)) goto TScrClear;
    smb_push_ret(e, 39); goto DrawMushroomIcon; Return_39: // draw player select icon

IncSubtask: // move onto next task
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)ScreenRoutineTask, &tmp); smb_inc(e, p_tmp); }
    goto Return;

//------------------------------------------------------------------------

WriteTopScore:
    smb_set(e, &e->a, (uint8_t)0xfa); // run display routine to display top score on title
    smb_push_ret(e, 40); goto UpdateNumber; Return_40:

IncModeTask_B: // move onto next mode
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)OperMode_Task, &tmp); smb_inc(e, p_tmp); }
    goto Return;

//------------------------------------------------------------------------

WriteGameText:
    smb_pha(e); // save text number to stack
    smb_shl(e, &e->a, 1);
    smb_set(e, &e->y, (uint8_t)e->a); // multiply by 2 and use as offset
    smb_compare(e, e->y, 0x04); // if set to do top status bar or world/lives display,
    if ((!e->c)) goto LdGameText;
    smb_compare(e, e->y, 0x08); // if set to do time-up or game over,
    if ((!e->c)) goto Chk2Players;
    smb_set(e, &e->y, (uint8_t)0x08); // otherwise warp zone, therefore set offset

Chk2Players: // check for number of players
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)NumberOfPlayers));
    if ((!e->z)) goto LdGameText;
    smb_inc(e, &e->y); // otherwise increment offset by one to not print name

LdGameText: // get offset to message we want to print
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(GameTextOffsets + e->y)));
    smb_set(e, &e->y, (uint8_t)0x00);

GameTextLoop: // load message data
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(GameText + e->x)));
    smb_compare(e, e->a, 0xff); // check for terminator
    if (e->z) goto EndGameText;
    smb_write(e, (VRAM_Buffer1 + e->y), e->a); // otherwise write data to buffer
    smb_inc(e, &e->x); // and increment increment
    smb_inc(e, &e->y);
    if ((!e->z)) goto GameTextLoop;

EndGameText: // put null terminator at end
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (VRAM_Buffer1 + e->y), e->a);
    smb_pla(e); // pull original text number from stack
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_compare(e, e->a, 0x04); // are we printing warp zone?
    if (e->c) goto PrintWarpZoneNumbers;
    smb_dec(e, &e->x); // are we printing the world/lives display?
    if ((!e->z)) goto CheckPlayerName;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)NumberofLives)); // otherwise, check number of lives
    e->c = (uint8_t)0; // and increment by one for display
    smb_add(e, &e->a, (uint8_t)0x01);
    smb_compare(e, e->a, 10); // more than 9 lives?
    if ((!e->c)) goto PutLives;
    smb_sub(e, &e->a, (uint8_t)10); // if so, subtract 10 and put a crown tile
    smb_set(e, &e->y, (uint8_t)0x9f); // next to the difference...strange things happen if
    smb_write(e, (VRAM_Buffer1 + 7), e->y); // the number of lives exceeds 19

PutLives:
    smb_write(e, (VRAM_Buffer1 + 8), e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // write world and level numbers (incremented for display)
    smb_inc(e, &e->y); // to the buffer in the spaces surrounding the dash
    smb_write(e, (VRAM_Buffer1 + 19), e->y);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)LevelNumber));
    smb_inc(e, &e->y);
    smb_write(e, (VRAM_Buffer1 + 21), e->y); // we're done here
    goto Return;

//------------------------------------------------------------------------

CheckPlayerName:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)NumberOfPlayers)); // check number of players
    if (e->z) goto ExitChkName;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPlayer)); // load current player
    smb_dec(e, &e->x); // check to see if current message number is for time up
    if ((!e->z)) goto ChkLuigi;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)OperMode)); // check for game over mode
    smb_compare(e, e->y, GameOverModeValue);
    if (e->z) goto ChkLuigi;
    smb_xor(e, &e->a, (uint8_t)0b00000001); // if not, must be time up, invert d0 to do other player

ChkLuigi:
    smb_shr(e, &e->a, 1);
    if ((!e->c)) goto ExitChkName;
    smb_set(e, &e->y, (uint8_t)0x04);

NameLoop: // otherwise, replace "MARIO" with "LUIGI"
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(LuigiName + e->y)));
    smb_write(e, ((VRAM_Buffer1 + 3) + e->y), e->a);
    smb_dec(e, &e->y);
    if ((!e->n)) goto NameLoop;

ExitChkName:
    goto Return;

//------------------------------------------------------------------------

PrintWarpZoneNumbers:
    smb_sub(e, &e->a, (uint8_t)0x04); // subtract 4 and then shift to the left
    smb_shl(e, &e->a, 1); // twice to get proper warp zone number
    smb_shl(e, &e->a, 1); // offset
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->y, (uint8_t)0x00);

WarpNumLoop: // print warp zone numbers into the
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(WarpZoneNumbers + e->x)));
    smb_write(e, ((VRAM_Buffer1 + 27) + e->y), e->a); // placeholders from earlier
    smb_inc(e, &e->x);
    smb_inc(e, &e->y); // put a number in every fourth space
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_compare(e, e->y, 0x0c);
    if ((!e->c)) goto WarpNumLoop;
    smb_set(e, &e->a, (uint8_t)0x2c); // load new buffer pointer at end of message
    goto SetVRAMOffset;

ResetSpritesAndScreenTimer:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenTimer)); // check if screen timer has expired
    if ((!e->z)) goto NoReset;
    smb_push_ret(e, 41); goto MoveAllSpritesOffscreen; Return_41: // otherwise reset sprites now

ResetScreenTimer:
    smb_set(e, &e->a, (uint8_t)0x07); // reset timer again
    smb_write(e, ScreenTimer, e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)ScreenRoutineTask, &tmp); smb_inc(e, p_tmp); } // move onto next task

NoReset:
    goto Return;

//------------------------------------------------------------------------

RenderAreaGraphics:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentColumnPos)); // store LSB of where we're at
    smb_and(e, &e->a, (uint8_t)0x01);
    smb_write(e, 0x05, e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer2_Offset)); // store vram buffer offset
    smb_write(e, 0x00, e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentNTAddr_Low)); // get current name table address we're supposed to render
    smb_write(e, ((VRAM_Buffer2 + 1) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentNTAddr_High));
    smb_write(e, (VRAM_Buffer2 + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)0x9a); // store length byte of 26 here with d7 set
    smb_write(e, ((VRAM_Buffer2 + 2) + e->y), e->a); // to increment by 32 (in columns)
    smb_set(e, &e->a, (uint8_t)0x00); // init attribute row
    smb_write(e, 0x04, e->a);
    smb_set(e, &e->x, (uint8_t)e->a);

DrawMTLoop: // store init value of 0 or incremented offset for buffer
    smb_write(e, 0x01, e->x);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MetatileBuffer + e->x))); // get first metatile number, and mask out all but 2 MSB
    smb_and(e, &e->a, (uint8_t)0b11000000);
    smb_write(e, 0x03, e->a); // store attribute table bits here
    smb_shl(e, &e->a, 1); // note that metatile format is:
    smb_rol(e, &e->a); // %xx000000 - attribute table bits,
    smb_rol(e, &e->a); // %00xxxxxx - metatile number
    smb_set(e, &e->y, (uint8_t)e->a); // rotate bits to d1-d0 and use as offset here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MetatileGraphics_Low + e->y))); // get address to graphics table from here
    smb_write(e, 0x06, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MetatileGraphics_High + e->y)));
    smb_write(e, 0x07, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MetatileBuffer + e->x))); // get metatile number again
    smb_shl(e, &e->a, 1); // multiply by 4 and use as tile offset
    smb_shl(e, &e->a, 1);
    smb_write(e, 0x02, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaParserTaskNum)); // get current task number for level processing and
    smb_and(e, &e->a, (uint8_t)0b00000001); // mask out all but LSB, then invert LSB, multiply by 2
    smb_xor(e, &e->a, (uint8_t)0b00000001); // to get the correct column position in the metatile,
    smb_shl(e, &e->a, 1); // then add to the tile offset so we can draw either side
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // of the metatiles
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x00)); // use vram buffer offset from before as X
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)0x06) + e->y)));
    smb_write(e, ((VRAM_Buffer2 + 3) + e->x), e->a); // get first tile number (top left or top right) and store
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)0x06) + e->y))); // now get the second (bottom left or bottom right) and store
    smb_write(e, ((VRAM_Buffer2 + 4) + e->x), e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x04)); // get current attribute row
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x05)); // get LSB of current column where we're at, and
    if ((!e->z)) goto RightCheck;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // get current row we're rendering
    smb_shr(e, &e->a, 1); // branch if LSB set (clear = top left, set = bottom left)
    if (e->c) goto LLeft;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x03, &tmp); smb_rol(e, p_tmp); } // rotate attribute bits 3 to the left
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x03, &tmp); smb_rol(e, p_tmp); } // thus in d1-d0, for upper left square
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x03, &tmp); smb_rol(e, p_tmp); }
    goto SetAttrib;

RightCheck: // get LSB of current row we're rendering
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01));
    smb_shr(e, &e->a, 1); // branch if set (clear = top right, set = bottom right)
    if (e->c) goto NextMTRow;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x03, &tmp); smb_shr(e, p_tmp, 1); } // shift attribute bits 4 to the right
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x03, &tmp); smb_shr(e, p_tmp, 1); } // thus in d3-d2, for upper right square
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x03, &tmp); smb_shr(e, p_tmp, 1); }
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x03, &tmp); smb_shr(e, p_tmp, 1); }
    goto SetAttrib;

LLeft: // shift attribute bits 2 to the right
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x03, &tmp); smb_shr(e, p_tmp, 1); }
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x03, &tmp); smb_shr(e, p_tmp, 1); } // thus in d5-d4 for lower left square

NextMTRow: // move onto next attribute row
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x04, &tmp); smb_inc(e, p_tmp); }

SetAttrib: // get previously saved bits from before
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AttributeBuffer + e->y)));
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x03)); // if any, and put new bits, if any, onto
    smb_write(e, (AttributeBuffer + e->y), e->a); // the old, and store
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_inc(e, p_tmp); } // increment vram buffer offset by 2
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_inc(e, p_tmp); }
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x01)); // get current gfx buffer row, and check for
    smb_inc(e, &e->x); // the bottom of the screen
    smb_compare(e, e->x, 0x0d);
    if ((!e->c)) goto DrawMTLoop;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x00)); // get current vram buffer offset, increment by 3
    smb_inc(e, &e->y); // (for name table address and length bytes)
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (VRAM_Buffer2 + e->y), e->a); // put null terminator at end of data for name table
    smb_write(e, VRAM_Buffer2_Offset, e->y); // store new buffer offset
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)CurrentNTAddr_Low, &tmp); smb_inc(e, p_tmp); } // increment name table address low
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentNTAddr_Low)); // check current low byte
    smb_and(e, &e->a, (uint8_t)0b00011111); // if no wraparound, just skip this part
    if ((!e->z)) goto ExitDrawM;
    smb_set(e, &e->a, (uint8_t)0x80); // if wraparound occurs, make sure low byte stays
    smb_write(e, CurrentNTAddr_Low, e->a); // just under the status bar
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentNTAddr_High)); // and then invert d2 of the name table address high
    smb_xor(e, &e->a, (uint8_t)0b00000100); // to move onto the next appropriate name table
    smb_write(e, CurrentNTAddr_High, e->a);

ExitDrawM: // jump to set buffer to $0341 and leave
    goto SetVRAMCtrl;

RenderAttributeTables:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentNTAddr_Low)); // get low byte of next name table address
    smb_and(e, &e->a, (uint8_t)0b00011111); // to be written to, mask out all but 5 LSB,
    e->c = (uint8_t)1; // subtract four
    smb_sub(e, &e->a, (uint8_t)0x04);
    smb_and(e, &e->a, (uint8_t)0b00011111); // mask out bits again and store
    smb_write(e, 0x01, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentNTAddr_High)); // get high byte and branch if borrow not set
    if (e->c) goto SetATHigh;
    smb_xor(e, &e->a, (uint8_t)0b00000100); // otherwise invert d2

SetATHigh: // mask out all other bits
    smb_and(e, &e->a, (uint8_t)0b00000100);
    smb_or(e, &e->a, (uint8_t)0x23); // add $2300 to the high byte and store
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // get low byte - 4, divide by 4, add offset for
    smb_shr(e, &e->a, 1); // attribute table and store
    smb_shr(e, &e->a, 1);
    smb_add(e, &e->a, (uint8_t)0xc0); // we should now have the appropriate block of
    smb_write(e, 0x01, e->a); // attribute table in our temp address
    smb_set(e, &e->x, (uint8_t)0x00);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer2_Offset)); // get buffer offset

AttribLoop:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_write(e, (VRAM_Buffer2 + e->y), e->a); // store high byte of attribute table address
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01));
    e->c = (uint8_t)0; // get low byte, add 8 because we want to start
    smb_add(e, &e->a, (uint8_t)0x08); // below the status bar, and store
    smb_write(e, ((VRAM_Buffer2 + 1) + e->y), e->a);
    smb_write(e, 0x01, e->a); // also store in temp again
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AttributeBuffer + e->x))); // fetch current attribute table byte and store
    smb_write(e, ((VRAM_Buffer2 + 3) + e->y), e->a); // in the buffer
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, ((VRAM_Buffer2 + 2) + e->y), e->a); // store length of 1 in buffer
    smb_shr(e, &e->a, 1);
    smb_write(e, (AttributeBuffer + e->x), e->a); // clear current byte in attribute buffer
    smb_inc(e, &e->y); // increment buffer offset by 4 bytes
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_inc(e, &e->x); // increment attribute offset and check to see
    smb_compare(e, e->x, 0x07); // if we're at the end yet
    if ((!e->c)) goto AttribLoop;
    smb_write(e, (VRAM_Buffer2 + e->y), e->a); // put null terminator at the end
    smb_write(e, VRAM_Buffer2_Offset, e->y); // store offset in case we want to do any more

SetVRAMCtrl:
    smb_set(e, &e->a, (uint8_t)0x06);
    smb_write(e, VRAM_Buffer_AddrCtrl, e->a); // set buffer to $0341 and leave
    goto Return;

//------------------------------------------------------------------------

ColorRotation:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_and(e, &e->a, (uint8_t)0x07); // mask out all but three LSB
    if ((!e->z)) goto ExitColorRot;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset)); // check vram buffer offset
    smb_compare(e, e->x, 0x31);
    if (e->c) goto ExitColorRot;
    smb_set(e, &e->y, (uint8_t)e->a); // otherwise use frame counter's 3 LSB as offset here

GetBlankPal: // get blank palette for palette 3
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BlankPalette + e->y)));
    smb_write(e, (VRAM_Buffer1 + e->x), e->a); // store it in the vram buffer
    smb_inc(e, &e->x); // increment offsets
    smb_inc(e, &e->y);
    smb_compare(e, e->y, 0x08);
    if ((!e->c)) goto GetBlankPal;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset)); // get current vram buffer offset
    smb_set(e, &e->a, (uint8_t)0x03);
    smb_write(e, 0x00, e->a); // set counter here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType)); // get area type
    smb_shl(e, &e->a, 1); // multiply by 4 to get proper offset
    smb_shl(e, &e->a, 1);
    smb_set(e, &e->y, (uint8_t)e->a); // save as offset here

GetAreaPal: // fetch palette to be written based on area type
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Palette3Data + e->y)));
    smb_write(e, ((VRAM_Buffer1 + 3) + e->x), e->a); // store it to overwrite blank palette in vram buffer
    smb_inc(e, &e->y);
    smb_inc(e, &e->x);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_dec(e, p_tmp); } // decrement counter
    if ((!e->n)) goto GetAreaPal;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset)); // get current vram buffer offset
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)ColorRotateOffset)); // get color cycling offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ColorRotatePalette + e->y)));
    smb_write(e, ((VRAM_Buffer1 + 4) + e->x), e->a); // get and store current color in second slot of palette
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset));
    e->c = (uint8_t)0; // add seven bytes to vram buffer offset
    smb_add(e, &e->a, (uint8_t)0x07);
    smb_write(e, VRAM_Buffer1_Offset, e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)ColorRotateOffset, &tmp); smb_inc(e, p_tmp); } // increment color cycling offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ColorRotateOffset));
    smb_compare(e, e->a, 0x06); // check to see if it's still in range
    if ((!e->c)) goto ExitColorRot;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, ColorRotateOffset, e->a); // otherwise, init to keep it in range

ExitColorRot: // leave
    goto Return;

//------------------------------------------------------------------------

RemoveCoin_Axe:
    smb_set(e, &e->y, (uint8_t)0x41); // set low byte so offset points to $0341
    smb_set(e, &e->a, (uint8_t)0x03); // load offset for default blank metatile
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)AreaType)); // check area type
    if ((!e->z)) goto WriteBlankMT;
    smb_set(e, &e->a, (uint8_t)0x04); // otherwise load offset for blank metatile used in water

WriteBlankMT: // do a sub to write blank metatile to vram buffer
    smb_push_ret(e, 42); goto PutBlockMetatile; Return_42:
    smb_set(e, &e->a, (uint8_t)0x06);
    smb_write(e, VRAM_Buffer_AddrCtrl, e->a); // set vram address controller to $0341 and leave
    goto Return;

//------------------------------------------------------------------------

ReplaceBlockMetatile:
    smb_push_ret(e, 43); goto WriteBlockMetatile; Return_43: // write metatile to vram buffer to replace block object
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Block_ResidualCounter, &tmp); smb_inc(e, p_tmp); } // increment unused counter (residual code)
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Block_RepFlag + e->x), &tmp); smb_dec(e, p_tmp); } // decrement flag (residual code)
    goto Return; // leave

//------------------------------------------------------------------------

DestroyBlockMetatile:
    smb_set(e, &e->a, (uint8_t)0x00); // force blank metatile if branched/jumped to this point

WriteBlockMetatile:
    smb_set(e, &e->y, (uint8_t)0x03); // load offset for blank metatile
    smb_compare(e, e->a, 0x00); // check contents of A for blank metatile
    if (e->z) goto UseBOffset;
    smb_set(e, &e->y, (uint8_t)0x00); // load offset for brick metatile w/ line
    smb_compare(e, e->a, 0x58);
    if (e->z) goto UseBOffset;
    smb_compare(e, e->a, 0x51);
    if (e->z) goto UseBOffset;
    smb_inc(e, &e->y); // increment offset for brick metatile w/o line
    smb_compare(e, e->a, 0x5d);
    if (e->z) goto UseBOffset;
    smb_compare(e, e->a, 0x52);
    if (e->z) goto UseBOffset;
    smb_inc(e, &e->y); // if any other metatile, increment offset for empty block

UseBOffset: // put Y in A
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset)); // get vram buffer offset
    smb_inc(e, &e->y); // move onto next byte
    smb_push_ret(e, 44); goto PutBlockMetatile; Return_44: // get appropriate block data and write to vram buffer

MoveVOffset: // decrement vram buffer offset
    smb_dec(e, &e->y);
    smb_set(e, &e->a, (uint8_t)e->y); // add 10 bytes to it
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)10);
    goto SetVRAMOffset; // branch to store as new vram buffer offset

PutBlockMetatile:
    smb_write(e, 0x00, e->x); // store control bit from SprDataOffset_Ctrl
    smb_write(e, 0x01, e->y); // store vram buffer offset for next byte
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1); // multiply A by four and use as X
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->y, (uint8_t)0x20); // load high byte for name table 0
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x06)); // get low byte of block buffer pointer
    smb_compare(e, e->a, 0xd0); // check to see if we're on odd-page block buffer
    if ((!e->c)) goto SaveHAdder;
    smb_set(e, &e->y, (uint8_t)0x24); // otherwise load high byte for name table 1

SaveHAdder: // save high byte here
    smb_write(e, 0x03, e->y);
    smb_and(e, &e->a, (uint8_t)0x0f); // mask out high nybble of block buffer pointer
    smb_shl(e, &e->a, 1); // multiply by 2 to get appropriate name table low byte
    smb_write(e, 0x04, e->a); // and then store it here
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, 0x05, e->a); // initialize temp high byte
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // get vertical high nybble offset used in block buffer routine
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x20); // add 32 pixels for the status bar
    smb_shl(e, &e->a, 1);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x05, &tmp); smb_rol(e, p_tmp); } // shift and rotate d7 onto d0 and d6 into carry
    smb_shl(e, &e->a, 1);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x05, &tmp); smb_rol(e, p_tmp); } // shift and rotate d6 onto d0 and d5 into carry
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x04)); // add low byte of name table and carry to vertical high nybble
    smb_write(e, 0x04, e->a); // and store here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x05)); // get whatever was in d7 and d6 of vertical high nybble
    smb_add(e, &e->a, (uint8_t)0x00); // add carry
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x03)); // then add high byte of name table
    smb_write(e, 0x05, e->a); // store here
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x01)); // get vram buffer offset to be used

RemBridge: // write top left and top right
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BlockGfxData + e->x)));
    smb_write(e, ((VRAM_Buffer1 + 2) + e->y), e->a); // tile numbers into first spot
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((BlockGfxData + 1) + e->x)));
    smb_write(e, ((VRAM_Buffer1 + 3) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((BlockGfxData + 2) + e->x))); // write bottom left and bottom
    smb_write(e, ((VRAM_Buffer1 + 7) + e->y), e->a); // right tiles numbers into
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((BlockGfxData + 3) + e->x))); // second spot
    smb_write(e, ((VRAM_Buffer1 + 8) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x04));
    smb_write(e, (VRAM_Buffer1 + e->y), e->a); // write low byte of name table
    e->c = (uint8_t)0; // into first slot as read
    smb_add(e, &e->a, (uint8_t)0x20); // add 32 bytes to value
    smb_write(e, ((VRAM_Buffer1 + 5) + e->y), e->a); // write low byte of name table
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x05)); // plus 32 bytes into second slot
    smb_write(e, ((VRAM_Buffer1 - 1) + e->y), e->a); // write high byte of name
    smb_write(e, ((VRAM_Buffer1 + 4) + e->y), e->a); // table address to both slots
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, ((VRAM_Buffer1 + 1) + e->y), e->a); // put length of 2 in
    smb_write(e, ((VRAM_Buffer1 + 6) + e->y), e->a); // both slots
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, ((VRAM_Buffer1 + 9) + e->y), e->a); // put null terminator at end
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x00)); // get offset control bit here
    goto Return; // and leave

//------------------------------------------------------------------------

JumpEngine:
    if (0) goto JumpEngine;
    smb_shl(e, &e->a, 1); // shift bit from contents of A
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_pla(e); // pull saved return address from stack
    smb_write(e, 0x04, e->a); // save to indirect
    smb_pla(e);
    smb_write(e, 0x05, e->a);
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)0x04) + e->y))); // load pointer from indirect
    smb_write(e, 0x06, e->a); // note that if an RTS is performed in next routine
    smb_inc(e, &e->y); // it will return to the execution before the sub
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)0x04) + e->y))); // that called this routine
    smb_write(e, 0x07, e->a);
     // jump to the address we loaded

InitializeNameTables:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PPU_STATUS)); // reset flip-flop
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Mirror_PPU_CTRL_REG1)); // load mirror of ppu reg $2000
    smb_or(e, &e->a, (uint8_t)0b00010000); // set sprites for first 4k and background for second 4k
    smb_and(e, &e->a, (uint8_t)0b11110000); // clear rest of lower nybble, leave higher alone
    smb_push_ret(e, 45); goto WritePPUReg1; Return_45:
    smb_set(e, &e->a, (uint8_t)0x24); // set vram address to start of name table 1
    smb_push_ret(e, 46); goto WriteNTAddr; Return_46:
    smb_set(e, &e->a, (uint8_t)0x20); // and then set it to name table 0

WriteNTAddr:
    smb_write(e, PPU_ADDRESS, e->a);
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, PPU_ADDRESS, e->a);
    smb_set(e, &e->x, (uint8_t)0x04); // clear name table with blank tile #24
    smb_set(e, &e->y, (uint8_t)0xc0);
    smb_set(e, &e->a, (uint8_t)0x24);

InitNTLoop: // count out exactly 768 tiles
    smb_write(e, PPU_DATA, e->a);
    smb_dec(e, &e->y);
    if ((!e->z)) goto InitNTLoop;
    smb_dec(e, &e->x);
    if ((!e->z)) goto InitNTLoop;
    smb_set(e, &e->y, (uint8_t)64); // now to clear the attribute table (with zero this time)
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_write(e, VRAM_Buffer1_Offset, e->a); // init vram buffer 1 offset
    smb_write(e, VRAM_Buffer1, e->a); // init vram buffer 1

InitATLoop:
    smb_write(e, PPU_DATA, e->a);
    smb_dec(e, &e->y);
    if ((!e->z)) goto InitATLoop;
    smb_write(e, HorizontalScroll, e->a); // reset scroll variables
    smb_write(e, VerticalScroll, e->a);
    goto InitScroll; // initialize scroll registers to zero

ReadJoypads:
    smb_set(e, &e->a, (uint8_t)0x01); // reset and clear strobe of joypad ports
    smb_write(e, JOYPAD_PORT, e->a);
    smb_shr(e, &e->a, 1);
    smb_set(e, &e->x, (uint8_t)e->a); // start with joypad 1's port
    smb_write(e, JOYPAD_PORT, e->a);
    smb_push_ret(e, 47); goto ReadPortBits; Return_47:
    smb_inc(e, &e->x); // increment for joypad 2's port

ReadPortBits:
    smb_set(e, &e->y, (uint8_t)0x08);

PortLoop: // push previous bit onto stack
    smb_pha(e);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(JOYPAD_PORT + e->x))); // read current bit on joypad port
    smb_write(e, 0x00, e->a); // check d1 and d0 of port output
    smb_shr(e, &e->a, 1); // this is necessary on the old
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // famicom systems in japan
    smb_shr(e, &e->a, 1);
    smb_pla(e); // read bits from stack
    smb_rol(e, &e->a); // rotate bit from carry flag
    smb_dec(e, &e->y);
    if ((!e->z)) goto PortLoop;
    smb_write(e, (SavedJoypadBits + e->x), e->a); // save controller status here always
    smb_pha(e);
    smb_and(e, &e->a, (uint8_t)0b00110000); // check for select or start
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(JoypadBitMask + e->x))); // if neither saved state nor current state
    if (e->z) goto Save8Bits;
    smb_pla(e);
    smb_and(e, &e->a, (uint8_t)0b11001111); // otherwise store without select
    smb_write(e, (SavedJoypadBits + e->x), e->a); // or start bits and leave
    goto Return;

//------------------------------------------------------------------------

Save8Bits:
    smb_pla(e);
    smb_write(e, (JoypadBitMask + e->x), e->a); // save with all bits in another place and leave
    goto Return;

//------------------------------------------------------------------------

WriteBufferToScreen:
    smb_write(e, PPU_ADDRESS, e->a); // store high byte of vram address
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)0x00) + e->y))); // load next byte (second)
    smb_write(e, PPU_ADDRESS, e->a); // store low byte of vram address
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)0x00) + e->y))); // load next byte (third)
    smb_shl(e, &e->a, 1); // shift to left and save in stack
    smb_pha(e);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Mirror_PPU_CTRL_REG1)); // load mirror of $2000,
    smb_or(e, &e->a, (uint8_t)0b00000100); // set ppu to increment by 32 by default
    if (e->c) goto SetupWrites;
    smb_and(e, &e->a, (uint8_t)0b11111011); // only increment by 1

SetupWrites: // write to register
    smb_push_ret(e, 48); goto WritePPUReg1; Return_48:
    smb_pla(e); // pull from stack and shift to left again
    smb_shl(e, &e->a, 1);
    if ((!e->c)) goto GetLength;
    smb_or(e, &e->a, (uint8_t)0b00000010); // otherwise set d1 and increment Y
    smb_inc(e, &e->y);

GetLength: // shift back to the right to get proper length
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1); // note that d1 will now be in carry
    smb_set(e, &e->x, (uint8_t)e->a);

OutputToVRAM: // if carry set, repeat loading the same byte
    if (e->c) goto RepeatByte;
    smb_inc(e, &e->y); // otherwise increment Y to load next byte

RepeatByte: // load more data from buffer and write to vram
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)0x00) + e->y)));
    smb_write(e, PPU_DATA, e->a);
    smb_dec(e, &e->x); // done writing?
    if ((!e->z)) goto OutputToVRAM;
    e->c = (uint8_t)1;
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // add end length plus one to the indirect at $00
    smb_write(e, 0x00, e->a); // to allow this routine to read another set of updates
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01));
    smb_write(e, 0x01, e->a);
    smb_set(e, &e->a, (uint8_t)0x3f); // sets vram address to $3f00
    smb_write(e, PPU_ADDRESS, e->a);
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, PPU_ADDRESS, e->a);
    smb_write(e, PPU_ADDRESS, e->a); // then reinitializes it for some reason
    smb_write(e, PPU_ADDRESS, e->a);

UpdateScreen: // reset flip-flop
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)PPU_STATUS));
    smb_set(e, &e->y, (uint8_t)0x00); // load first byte from indirect as a pointer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)0x00) + e->y)));
    if ((!e->z)) goto WriteBufferToScreen;

InitScroll: // store contents of A into scroll registers
    smb_write(e, PPU_SCROLL_REG, e->a);
    smb_write(e, PPU_SCROLL_REG, e->a); // and end whatever subroutine led us here
    goto Return;

//------------------------------------------------------------------------

WritePPUReg1:
    smb_write(e, PPU_CTRL_REG1, e->a); // write contents of A to PPU register 1
    smb_write(e, Mirror_PPU_CTRL_REG1, e->a); // and its mirror
    goto Return;

//------------------------------------------------------------------------

PrintStatusBarNumbers:
    smb_write(e, 0x00, e->a); // store player-specific offset
    smb_push_ret(e, 49); goto OutputNumbers; Return_49: // use first nybble to print the coin display
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // move high nybble to low
    smb_shr(e, &e->a, 1); // and print to score display
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);

OutputNumbers:
    e->c = (uint8_t)0; // add 1 to low nybble
    smb_add(e, &e->a, (uint8_t)0x01);
    smb_and(e, &e->a, (uint8_t)0b00001111); // mask out high nybble
    smb_compare(e, e->a, 0x06);
    if (e->c) goto ExitOutputN;
    smb_pha(e); // save incremented value to stack for now and
    smb_shl(e, &e->a, 1); // shift to left and use as offset
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset)); // get current buffer pointer
    smb_set(e, &e->a, (uint8_t)0x20); // put at top of screen by default
    smb_compare(e, e->y, 0x00); // are we writing top score on title screen?
    if ((!e->z)) goto SetupNums;
    smb_set(e, &e->a, (uint8_t)0x22); // if so, put further down on the screen

SetupNums:
    smb_write(e, (VRAM_Buffer1 + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(StatusBarData + e->y))); // write low vram address and length of thing
    smb_write(e, ((VRAM_Buffer1 + 1) + e->x), e->a); // we're printing to the buffer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((StatusBarData + 1) + e->y)));
    smb_write(e, ((VRAM_Buffer1 + 2) + e->x), e->a);
    smb_write(e, 0x03, e->a); // save length byte in counter
    smb_write(e, 0x02, e->x); // and buffer pointer elsewhere for now
    smb_pla(e); // pull original incremented value from stack
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(StatusBarOffset + e->x))); // load offset to value we want to write
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((StatusBarData + 1) + e->y))); // subtract from length byte we read before
    smb_set(e, &e->y, (uint8_t)e->a); // use value as offset to display digits
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x02));

DigitPLoop: // write digits to the buffer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(DisplayDigits + e->y)));
    smb_write(e, ((VRAM_Buffer1 + 3) + e->x), e->a);
    smb_inc(e, &e->x);
    smb_inc(e, &e->y);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x03, &tmp); smb_dec(e, p_tmp); } // do this until all the digits are written
    if ((!e->z)) goto DigitPLoop;
    smb_set(e, &e->a, (uint8_t)0x00); // put null terminator at end
    smb_write(e, ((VRAM_Buffer1 + 3) + e->x), e->a);
    smb_inc(e, &e->x); // increment buffer pointer by 3
    smb_inc(e, &e->x);
    smb_inc(e, &e->x);
    smb_write(e, VRAM_Buffer1_Offset, e->x); // store it in case we want to use it again

ExitOutputN:
    goto Return;

//------------------------------------------------------------------------

DigitsMathRoutine:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode)); // check mode of operation
    smb_compare(e, e->a, TitleScreenModeValue);
    if (e->z) goto EraseDMods;
    smb_set(e, &e->x, (uint8_t)0x05);

AddModLoop: // load digit amount to increment
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(DigitModifier + e->x)));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(DisplayDigits + e->y))); // add to current digit
    if (e->n) goto BorrowOne;
    smb_compare(e, e->a, 10);
    if (e->c) goto CarryOne;

StoreNewD: // store as new score or game timer digit
    smb_write(e, (DisplayDigits + e->y), e->a);
    smb_dec(e, &e->y); // move onto next digits in score or game timer
    smb_dec(e, &e->x); // and digit amounts to increment
    if ((!e->n)) goto AddModLoop;

EraseDMods: // store zero here
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_set(e, &e->x, (uint8_t)0x06); // start with the last digit

EraseMLoop: // initialize the digit amounts to increment
    smb_write(e, ((DigitModifier - 1) + e->x), e->a);
    smb_dec(e, &e->x);
    if ((!e->n)) goto EraseMLoop;
    goto Return;

//------------------------------------------------------------------------

BorrowOne: // decrement the previous digit, then put $09 in
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)((DigitModifier - 1) + e->x), &tmp); smb_dec(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)0x09); // the game timer digit we're currently on to "borrow
    if ((!e->z)) goto StoreNewD;

CarryOne: // subtract ten from our digit to make it a
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)10); // proper BCD number, then increment the digit
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)((DigitModifier - 1) + e->x), &tmp); smb_inc(e, p_tmp); } // preceding current digit to "carry the one" properly
    goto StoreNewD; // go back to just after we branched here

UpdateTopScore:
    smb_set(e, &e->x, (uint8_t)0x05); // start with mario's score
    smb_push_ret(e, 50); goto TopScoreCheck; Return_50:
    smb_set(e, &e->x, (uint8_t)0x0b); // now do luigi's score

TopScoreCheck:
    smb_set(e, &e->y, (uint8_t)0x05); // start with the lowest digit
    e->c = (uint8_t)1;

GetScoreDiff: // subtract each player digit from each high score digit
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerScoreDisplay + e->x)));
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(TopScoreDisplay + e->y))); // from lowest to highest, if any top score digit exceeds
    smb_dec(e, &e->x); // any player digit, borrow will be set until a subsequent
    smb_dec(e, &e->y); // subtraction clears it (player digit is higher than top)
    if ((!e->n)) goto GetScoreDiff;
    if ((!e->c)) goto NoTopSc;
    smb_inc(e, &e->x); // increment X and Y once to the start of the score
    smb_inc(e, &e->y);

CopyScore: // store player's score digits into high score memory area
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerScoreDisplay + e->x)));
    smb_write(e, (TopScoreDisplay + e->y), e->a);
    smb_inc(e, &e->x);
    smb_inc(e, &e->y);
    smb_compare(e, e->y, 0x06); // do this until we have stored them all
    if ((!e->c)) goto CopyScore;

NoTopSc:
    goto Return;

//------------------------------------------------------------------------

InitializeGame:
    smb_set(e, &e->y, (uint8_t)0x6f); // clear all memory as in initialization procedure,
    smb_push_ret(e, 51); goto InitializeMemory; Return_51: // but this time, clear only as far as $076f
    smb_set(e, &e->y, (uint8_t)0x1f);

ClrSndLoop: // clear out memory used
    smb_write(e, (SoundMemory + e->y), e->a);
    smb_dec(e, &e->y); // by the sound engines
    if ((!e->n)) goto ClrSndLoop;
    smb_set(e, &e->a, (uint8_t)0x18); // set demo timer
    smb_write(e, DemoTimer, e->a);
    smb_push_ret(e, 52); goto LoadAreaPointer; Return_52:

InitializeArea:
    smb_set(e, &e->y, (uint8_t)0x4b); // clear all memory again, only as far as $074b
    smb_push_ret(e, 53); goto InitializeMemory; Return_53: // this is only necessary if branching from
    smb_set(e, &e->x, (uint8_t)0x21);
    smb_set(e, &e->a, (uint8_t)0x00);

ClrTimersLoop: // clear out memory between
    smb_write(e, (Timers + e->x), e->a);
    smb_dec(e, &e->x); // $0780 and $07a1
    if ((!e->n)) goto ClrTimersLoop;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)HalfwayPage));
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AltEntranceControl)); // if AltEntranceControl not set, use halfway page, if any found
    if (e->z) goto StartPage;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EntrancePage)); // otherwise use saved entry page number here

StartPage: // set as value here
    smb_write(e, ScreenLeft_PageLoc, e->a);
    smb_write(e, CurrentPageLoc, e->a); // also set as current page
    smb_write(e, BackloadingFlag, e->a); // set flag here if halfway page or saved entry page number found
    smb_push_ret(e, 54); goto GetScreenPosition; Return_54: // get pixel coordinates for screen borders
    smb_set(e, &e->y, (uint8_t)0x20); // if on odd numbered page, use $2480 as start of rendering
    smb_and(e, &e->a, (uint8_t)0b00000001); // otherwise use $2080, this address used later as name table
    if (e->z) goto SetInitNTHigh;
    smb_set(e, &e->y, (uint8_t)0x24);

SetInitNTHigh: // store name table address
    smb_write(e, CurrentNTAddr_High, e->y);
    smb_set(e, &e->y, (uint8_t)0x80);
    smb_write(e, CurrentNTAddr_Low, e->y);
    smb_shl(e, &e->a, 1); // store LSB of page number in high nybble
    smb_shl(e, &e->a, 1); // of block buffer column position
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_write(e, BlockBufferColumnPos, e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)AreaObjectLength, &tmp); smb_dec(e, p_tmp); } // set area object lengths for all empty
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(AreaObjectLength + 1), &tmp); smb_dec(e, p_tmp); }
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(AreaObjectLength + 2), &tmp); smb_dec(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)0x0b); // set value for renderer to update 12 column sets
    smb_write(e, ColumnSets, e->a); // 12 column sets = 24 metatile columns = 1 1/2 screens
    smb_push_ret(e, 55); goto GetAreaDataAddrs; Return_55: // get enemy and level addresses and load header
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PrimaryHardMode)); // check to see if primary hard mode has been activated
    if ((!e->z)) goto SetSecHard;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // otherwise check world number
    smb_compare(e, e->a, World5); // if less than 5, do not activate secondary
    if ((!e->c)) goto CheckHalfway;
    if ((!e->z)) goto SetSecHard;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)LevelNumber)); // otherwise, world 5, so check level number
    smb_compare(e, e->a, Level3); // if 1 or 2, do not set secondary hard mode flag
    if ((!e->c)) goto CheckHalfway;

SetSecHard: // set secondary hard mode flag for areas 5-3 and beyond
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)SecondaryHardMode, &tmp); smb_inc(e, p_tmp); }

CheckHalfway:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)HalfwayPage));
    if (e->z) goto DoneInitArea;
    smb_set(e, &e->a, (uint8_t)0x02); // if halfway page set, overwrite start position from header
    smb_write(e, PlayerEntranceCtrl, e->a);

DoneInitArea: // silence music
    smb_set(e, &e->a, (uint8_t)Silence);
    smb_write(e, AreaMusicQueue, e->a);
    smb_set(e, &e->a, (uint8_t)0x01); // disable screen output
    smb_write(e, DisableScreenFlag, e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)OperMode_Task, &tmp); smb_inc(e, p_tmp); } // increment one of the modes
    goto Return;

//------------------------------------------------------------------------

PrimaryGameSetup:
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, FetchNewGameTimerFlag, e->a); // set flag to load game timer from header
    smb_write(e, PlayerSize, e->a); // set player's size to small
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, NumberofLives, e->a); // give each player three lives
    smb_write(e, OffScr_NumberofLives, e->a);

SecondaryGameSetup:
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, DisableScreenFlag, e->a); // enable screen output
    smb_set(e, &e->y, (uint8_t)e->a);

ClearVRLoop: // clear buffer at $0300-$03ff
    smb_write(e, ((VRAM_Buffer1 - 1) + e->y), e->a);
    smb_inc(e, &e->y);
    if ((!e->z)) goto ClearVRLoop;
    smb_write(e, GameTimerExpiredFlag, e->a); // clear game timer exp flag
    smb_write(e, DisableIntermediate, e->a); // clear skip lives display flag
    smb_write(e, BackloadingFlag, e->a); // clear value here
    smb_set(e, &e->a, (uint8_t)0xff);
    smb_write(e, BalPlatformAlignment, e->a); // initialize balance platform assignment flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_PageLoc)); // get left side page location
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Mirror_PPU_CTRL_REG1, &tmp); smb_shr(e, p_tmp, 1); } // shift LSB of ppu register #1 mirror out
    smb_and(e, &e->a, (uint8_t)0x01); // mask out all but LSB of page location
    smb_ror(e, &e->a); // rotate LSB of page location into carry then onto mirror
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Mirror_PPU_CTRL_REG1, &tmp); smb_rol(e, p_tmp); } // this is to set the proper PPU name table
    smb_push_ret(e, 56); goto GetAreaMusic; Return_56: // load proper music into queue
    smb_set(e, &e->a, (uint8_t)0x38); // load sprite shuffle amounts to be used later
    smb_write(e, (SprShuffleAmt + 2), e->a);
    smb_set(e, &e->a, (uint8_t)0x48);
    smb_write(e, (SprShuffleAmt + 1), e->a);
    smb_set(e, &e->a, (uint8_t)0x58);
    smb_write(e, SprShuffleAmt, e->a);
    smb_set(e, &e->x, (uint8_t)0x0e); // load default OAM offsets into $06e4-$06f2

ShufAmtLoop:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(DefaultSprOffsets + e->x)));
    smb_write(e, (SprDataOffset + e->x), e->a);
    smb_dec(e, &e->x); // do this until they're all set
    if ((!e->n)) goto ShufAmtLoop;
    smb_set(e, &e->y, (uint8_t)0x03); // set up sprite #0

ISpr0Loop:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Sprite0Data + e->y)));
    smb_write(e, (Sprite_Data + e->y), e->a);
    smb_dec(e, &e->y);
    if ((!e->n)) goto ISpr0Loop;
    smb_push_ret(e, 57); goto DoNothing2; Return_57: // these jsrs doesn't do anything useful
    smb_push_ret(e, 58); goto DoNothing1; Return_58:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Sprite0HitDetectFlag, &tmp); smb_inc(e, p_tmp); } // set sprite #0 check flag
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)OperMode_Task, &tmp); smb_inc(e, p_tmp); } // increment to next task
    goto Return;

//------------------------------------------------------------------------

InitializeMemory:
    smb_set(e, &e->x, (uint8_t)0x07); // set initial high byte to $0700-$07ff
    smb_set(e, &e->a, (uint8_t)0x00); // set initial low byte to start of page (at $00 of page)
    smb_write(e, 0x06, e->a);

InitPageLoop:
    smb_write(e, 0x07, e->x);

InitByteLoop: // check to see if we're on the stack ($0100-$01ff)
    smb_compare(e, e->x, 0x01);
    if ((!e->z)) goto InitByte;
    smb_compare(e, e->y, 0x60); // otherwise, check to see if we're at $0160-$01ff
    if (e->c) goto SkipByte;

InitByte: // otherwise, initialize byte with current low byte in Y
    smb_write(e, (smb_w(e, (uint16_t)0x06) + e->y), e->a);

SkipByte:
    smb_dec(e, &e->y);
    smb_compare(e, e->y, 0xff); // do this until all bytes in page have been erased
    if ((!e->z)) goto InitByteLoop;
    smb_dec(e, &e->x); // go onto the next page
    if ((!e->n)) goto InitPageLoop;
    goto Return;

//------------------------------------------------------------------------

GetAreaMusic:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode)); // if in title screen mode, leave
    if (e->z) goto ExitGetM;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AltEntranceControl)); // check for specific alternate mode of entry
    smb_compare(e, e->a, 0x02); // if found, branch without checking starting position
    if (e->z) goto ChkAreaType;
    smb_set(e, &e->y, (uint8_t)0x05); // select music for pipe intro scene by default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerEntranceCtrl)); // check value from level header for certain values
    smb_compare(e, e->a, 0x06);
    if (e->z) goto StoreMusic;
    smb_compare(e, e->a, 0x07); // start position either value $06 or $07
    if (e->z) goto StoreMusic;

ChkAreaType: // load area type as offset for music bit
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CloudTypeOverride));
    if (e->z) goto StoreMusic;
    smb_set(e, &e->y, (uint8_t)0x04); // select music for cloud type level if found

StoreMusic: // otherwise select appropriate music for level type
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MusicSelectData + e->y)));
    smb_write(e, AreaMusicQueue, e->a); // store in queue and leave

ExitGetM:
    goto Return;

//------------------------------------------------------------------------

Entrance_GameTimerSetup:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_PageLoc)); // set current page for area objects
    smb_write(e, Player_PageLoc, e->a); // as page location for player
    smb_set(e, &e->a, (uint8_t)0x28); // store value here
    smb_write(e, VerticalForceDown, e->a); // for fractional movement downwards if necessary
    smb_set(e, &e->a, (uint8_t)0x01); // set high byte of player position and
    smb_write(e, PlayerFacingDir, e->a); // set facing direction so that player faces right
    smb_write(e, Player_Y_HighPos, e->a);
    smb_set(e, &e->a, (uint8_t)0x00); // set player state to on the ground by default
    smb_write(e, Player_State, e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Player_CollisionBits, &tmp); smb_dec(e, p_tmp); } // initialize player's collision bits
    smb_set(e, &e->y, (uint8_t)0x00); // initialize halfway page
    smb_write(e, HalfwayPage, e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType)); // check area type
    if ((!e->z)) goto ChkStPos;
    smb_inc(e, &e->y);

ChkStPos:
    smb_write(e, SwimmingFlag, e->y);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)PlayerEntranceCtrl)); // get starting position loaded from header
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AltEntranceControl)); // check alternate mode of entry flag for 0 or 1
    if (e->z) goto SetStPos;
    smb_compare(e, e->y, 0x01);
    if (e->z) goto SetStPos;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)((AltYPosOffset - 2) + e->y))); // if not 0 or 1, override $0710 with new offset in X

SetStPos: // load appropriate horizontal position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerStarting_X_Pos + e->y)));
    smb_write(e, Player_X_Position, e->a); // and vertical positions for the player, using
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerStarting_Y_Pos + e->x))); // AltEntranceControl as offset for horizontal and either $0710
    smb_write(e, Player_Y_Position, e->a); // or value that overwrote $0710 as offset for vertical
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerBGPriorityData + e->x)));
    smb_write(e, Player_SprAttrib, e->a); // set player sprite attributes using offset in X
    smb_push_ret(e, 59); goto GetPlayerColors; Return_59: // get appropriate player palette
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)GameTimerSetting)); // get timer control value from header
    if (e->z) goto ChkOverR;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FetchNewGameTimerFlag)); // do we need to set the game timer? if not, use
    if (e->z) goto ChkOverR;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(GameTimerData + e->y))); // if game timer is set and game timer flag is also set,
    smb_write(e, GameTimerDisplay, e->a); // use value of game timer control for first digit of game timer
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (GameTimerDisplay + 2), e->a); // set last digit of game timer to 1
    smb_shr(e, &e->a, 1);
    smb_write(e, (GameTimerDisplay + 1), e->a); // set second digit of game timer
    smb_write(e, FetchNewGameTimerFlag, e->a); // clear flag for game timer reset
    smb_write(e, StarInvincibleTimer, e->a); // clear star mario timer

ChkOverR: // if controller bits not set, branch to skip this part
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)JoypadOverride));
    if (e->z) goto ChkSwimE;
    smb_set(e, &e->a, (uint8_t)0x03); // set player state to climbing
    smb_write(e, Player_State, e->a);
    smb_set(e, &e->x, (uint8_t)0x00); // set offset for first slot, for block object
    smb_push_ret(e, 60); goto InitBlock_XY_Pos; Return_60:
    smb_set(e, &e->a, (uint8_t)0xf0); // set vertical coordinate for block object
    smb_write(e, Block_Y_Position, e->a);
    smb_set(e, &e->x, (uint8_t)0x05); // set offset in X for last enemy object buffer slot
    smb_set(e, &e->y, (uint8_t)0x00); // set offset in Y for object coordinates used earlier
    smb_push_ret(e, 61); goto Setup_Vine; Return_61: // do a sub to grow vine

ChkSwimE: // if level not water-type,
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType));
    if ((!e->z)) goto SetPESub;
    smb_push_ret(e, 62); goto SetupBubble; Return_62: // otherwise, execute sub to set up air bubbles

SetPESub: // set to run player entrance subroutine
    smb_set(e, &e->a, (uint8_t)0x07);
    smb_write(e, GameEngineSubroutine, e->a); // on the next frame of game engine
    goto Return;

//------------------------------------------------------------------------

PlayerLoseLife:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)DisableScreenFlag, &tmp); smb_inc(e, p_tmp); } // disable screen and sprite 0 check
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, Sprite0HitDetectFlag, e->a);
    smb_set(e, &e->a, (uint8_t)Silence); // silence music
    smb_write(e, EventMusicQueue, e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)NumberofLives, &tmp); smb_dec(e, p_tmp); } // take one life from player
    if ((!e->n)) goto StillInGame;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, OperMode_Task, e->a); // initialize mode task,
    smb_set(e, &e->a, (uint8_t)GameOverModeValue); // switch to game over mode
    smb_write(e, OperMode, e->a); // and leave
    goto Return;

//------------------------------------------------------------------------

StillInGame: // multiply world number by 2 and use
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber));
    smb_shl(e, &e->a, 1); // as offset
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)LevelNumber)); // if in area -3 or -4, increment
    smb_and(e, &e->a, (uint8_t)0x02); // offset by one byte, otherwise
    if (e->z) goto GetHalfway;
    smb_inc(e, &e->x);

GetHalfway: // get halfway page number with offset
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(HalfwayPageNybbles + e->x)));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)LevelNumber)); // check area number's LSB
    smb_shr(e, &e->a, 1);
    smb_set(e, &e->a, (uint8_t)e->y); // if in area -2 or -4, use lower nybble
    if (e->c) goto MaskHPNyb;
    smb_shr(e, &e->a, 1); // move higher nybble to lower if area
    smb_shr(e, &e->a, 1); // number is -1 or -3
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);

MaskHPNyb: // mask out all but lower nybble
    smb_and(e, &e->a, (uint8_t)0b00001111);
    smb_compare(e, e->a, smb_read(e, (uint16_t)ScreenLeft_PageLoc));
    if (e->z) goto SetHalfway;
    if ((!e->c)) goto SetHalfway;
    smb_set(e, &e->a, (uint8_t)0x00); // beginning of the level

SetHalfway: // store as halfway page for player
    smb_write(e, HalfwayPage, e->a);
    smb_push_ret(e, 63); goto TransposePlayers; Return_63: // switch players around if 2-player game
    goto ContinueGame; // continue the game

GameOverMode:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode_Task));
    switch (e->a)
    {
    case 0:
        goto SetupGameOver;
    case 1:
        goto ScreenRoutines;
    case 2:
        goto RunGameOver;
    }

SetupGameOver:
    smb_set(e, &e->a, (uint8_t)0x00); // reset screen routine task control for title screen, game,
    smb_write(e, ScreenRoutineTask, e->a); // and game over modes
    smb_write(e, Sprite0HitDetectFlag, e->a); // disable sprite 0 check
    smb_set(e, &e->a, (uint8_t)GameOverMusic);
    smb_write(e, EventMusicQueue, e->a); // put game over music in secondary queue
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)DisableScreenFlag, &tmp); smb_inc(e, p_tmp); } // disable screen output
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)OperMode_Task, &tmp); smb_inc(e, p_tmp); } // set secondary mode to 1
    goto Return;

//------------------------------------------------------------------------

RunGameOver:
    smb_set(e, &e->a, (uint8_t)0x00); // reenable screen
    smb_write(e, DisableScreenFlag, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SavedJoypad1Bits)); // check controller for start pressed
    smb_and(e, &e->a, (uint8_t)Start_Button);
    if ((!e->z)) goto TerminateGame;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenTimer)); // if not pressed, wait for
    if ((!e->z)) goto GameIsOn;

TerminateGame:
    smb_set(e, &e->a, (uint8_t)Silence); // silence music
    smb_write(e, EventMusicQueue, e->a);
    smb_push_ret(e, 64); goto TransposePlayers; Return_64: // check if other player can keep
    if ((!e->c)) goto ContinueGame;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // otherwise put world number of current
    smb_write(e, ContinueWorld, e->a); // player into secret continue function variable
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_shl(e, &e->a, 1); // residual ASL instruction
    smb_write(e, OperMode_Task, e->a); // reset all modes to title screen and
    smb_write(e, ScreenTimer, e->a); // leave
    smb_write(e, OperMode, e->a);
    goto Return;

//------------------------------------------------------------------------

ContinueGame:
    smb_push_ret(e, 65); goto LoadAreaPointer; Return_65: // update level pointer with
    smb_set(e, &e->a, (uint8_t)0x01); // actual world and area numbers, then
    smb_write(e, PlayerSize, e->a); // reset player's size, status, and
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)FetchNewGameTimerFlag, &tmp); smb_inc(e, p_tmp); } // set game timer flag to reload
    smb_set(e, &e->a, (uint8_t)0x00); // game timer from header
    smb_write(e, TimerControl, e->a); // also set flag for timers to count again
    smb_write(e, PlayerStatus, e->a);
    smb_write(e, GameEngineSubroutine, e->a); // reset task for game core
    smb_write(e, OperMode_Task, e->a); // set modes and leave
    smb_set(e, &e->a, (uint8_t)0x01); // if in game over mode, switch back to
    smb_write(e, OperMode, e->a); // game mode, because game is still on

GameIsOn:
    goto Return;

//------------------------------------------------------------------------

TransposePlayers:
    e->c = (uint8_t)1; // set carry flag by default to end game
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)NumberOfPlayers)); // if only a 1 player game, leave
    if (e->z) goto ExTrans;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OffScr_NumberofLives)); // does offscreen player have any lives left?
    if (e->n) goto ExTrans;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPlayer)); // invert bit to update
    smb_xor(e, &e->a, (uint8_t)0b00000001); // which player is on the screen
    smb_write(e, CurrentPlayer, e->a);
    smb_set(e, &e->x, (uint8_t)0x06);

TransLoop: // transpose the information
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(OnscreenPlayerInfo + e->x)));
    smb_pha(e); // of the onscreen player
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(OffscreenPlayerInfo + e->x))); // with that of the offscreen player
    smb_write(e, (OnscreenPlayerInfo + e->x), e->a);
    smb_pla(e);
    smb_write(e, (OffscreenPlayerInfo + e->x), e->a);
    smb_dec(e, &e->x);
    if ((!e->n)) goto TransLoop;
    e->c = (uint8_t)0; // clear carry flag to get game going

ExTrans:
    goto Return;

//------------------------------------------------------------------------

DoNothing1:
    smb_set(e, &e->a, (uint8_t)0xff); // this is residual code, this value is
    smb_write(e, 0x06c9, e->a); // not used anywhere in the program

DoNothing2:
    goto Return;

//------------------------------------------------------------------------

AreaParserTaskHandler:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaParserTaskNum)); // check number of tasks here
    if ((!e->z)) goto DoAPTasks;
    smb_set(e, &e->y, (uint8_t)0x08);
    smb_write(e, AreaParserTaskNum, e->y); // otherwise, set eight by default

DoAPTasks:
    smb_dec(e, &e->y);
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_push_ret(e, 66); goto AreaParserTasks; Return_66:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)AreaParserTaskNum, &tmp); smb_dec(e, p_tmp); } // if all tasks not complete do not
    if ((!e->z)) goto SkipATRender;
    smb_push_ret(e, 67); goto RenderAttributeTables; Return_67:

SkipATRender:
    goto Return;

//------------------------------------------------------------------------

AreaParserTasks:
    switch (e->a)
    {
    case 0:
        goto IncrementColumnPos;
    case 1:
        goto RenderAreaGraphics;
    case 2:
        goto RenderAreaGraphics;
    case 3:
        goto AreaParserCore;
    case 4:
        goto IncrementColumnPos;
    case 5:
        goto RenderAreaGraphics;
    case 6:
        goto RenderAreaGraphics;
    case 7:
        goto AreaParserCore;
    }

IncrementColumnPos:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)CurrentColumnPos, &tmp); smb_inc(e, p_tmp); } // increment column where we're at
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentColumnPos));
    smb_and(e, &e->a, (uint8_t)0b00001111); // mask out higher nybble
    if ((!e->z)) goto NoColWrap;
    smb_write(e, CurrentColumnPos, e->a); // if no bits left set, wrap back to zero (0-f)
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)CurrentPageLoc, &tmp); smb_inc(e, p_tmp); } // and increment page number where we're at

NoColWrap: // increment column offset where we're at
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)BlockBufferColumnPos, &tmp); smb_inc(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BlockBufferColumnPos));
    smb_and(e, &e->a, (uint8_t)0b00011111); // mask out all but 5 LSB (0-1f)
    smb_write(e, BlockBufferColumnPos, e->a); // and save
    goto Return;

//------------------------------------------------------------------------

AreaParserCore:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BackloadingFlag)); // check to see if we are starting right of start
    if (e->z) goto RenderSceneryTerrain;
    smb_push_ret(e, 68); goto ProcessAreaData; Return_68: // otherwise skip ahead and load level data

RenderSceneryTerrain:
    smb_set(e, &e->x, (uint8_t)0x0c);
    smb_set(e, &e->a, (uint8_t)0x00);

ClrMTBuf: // clear out metatile buffer
    smb_write(e, (MetatileBuffer + e->x), e->a);
    smb_dec(e, &e->x);
    if ((!e->n)) goto ClrMTBuf;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)BackgroundScenery)); // do we need to render the background scenery?
    if (e->z) goto RendFore;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPageLoc)); // otherwise check for every third page

ThirdP:
    smb_compare(e, e->a, 0x03);
    if (e->n) goto RendBack;
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x03); // if 3 or more, subtract 3 and
    if ((!e->n)) goto ThirdP;

RendBack: // move results to higher nybble
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((BSceneDataOffsets - 1) + e->y))); // add to it offset loaded from here
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentColumnPos)); // add to the result our current column position
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BackSceneryData + e->x))); // load data from sum of offsets
    if (e->z) goto RendFore;
    smb_pha(e);
    smb_and(e, &e->a, (uint8_t)0x0f); // save to stack and clear high nybble
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x01); // subtract one (because low nybble is $01-$0c)
    smb_write(e, 0x00, e->a); // save low nybble
    smb_shl(e, &e->a, 1); // multiply by three (shift to left and add result to old one)
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // note that since d7 was nulled, the carry flag is always clear
    smb_set(e, &e->x, (uint8_t)e->a); // save as offset for background scenery metatile data
    smb_pla(e); // get high nybble from stack, move low
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_set(e, &e->y, (uint8_t)e->a); // use as second offset (used to determine height)
    smb_set(e, &e->a, (uint8_t)0x03); // use previously saved memory location for counter
    smb_write(e, 0x00, e->a);

SceLoop1: // load metatile data from offset of (lsb - 1) * 3
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BackSceneryMetatiles + e->x)));
    smb_write(e, (MetatileBuffer + e->y), e->a); // store into buffer from offset of (msb / 16)
    smb_inc(e, &e->x);
    smb_inc(e, &e->y);
    smb_compare(e, e->y, 0x0b); // if at this location, leave loop
    if (e->z) goto RendFore;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_dec(e, p_tmp); } // decrement until counter expires, barring exception
    if ((!e->z)) goto SceLoop1;

RendFore: // check for foreground data needed or not
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ForegroundScenery));
    if (e->z) goto RendTerr;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)((FSceneDataOffsets - 1) + e->x))); // load offset from location offset by header value, then
    smb_set(e, &e->x, (uint8_t)0x00); // reinit X

SceLoop2: // load data until counter expires
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ForeSceneryData + e->y)));
    if (e->z) goto NoFore;
    smb_write(e, (MetatileBuffer + e->x), e->a);

NoFore:
    smb_inc(e, &e->y);
    smb_inc(e, &e->x);
    smb_compare(e, e->x, 0x0d); // store up to end of metatile buffer
    if ((!e->z)) goto SceLoop2;

RendTerr: // check world type for water level
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType));
    if ((!e->z)) goto TerMTile;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // check world number, if not world number eight
    smb_compare(e, e->a, World8); // then skip this part
    if ((!e->z)) goto TerMTile;
    smb_set(e, &e->a, (uint8_t)0x62); // if set as water level and world number eight,
    goto StoreMT; // use castle wall metatile as terrain type

TerMTile: // otherwise get appropriate metatile for area type
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(TerrainMetatiles + e->y)));
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)CloudTypeOverride)); // check for cloud type override
    if (e->z) goto StoreMT;
    smb_set(e, &e->a, (uint8_t)0x88); // use cloud block terrain

StoreMT: // store value here
    smb_write(e, 0x07, e->a);
    smb_set(e, &e->x, (uint8_t)0x00); // initialize X, use as metatile buffer offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TerrainControl)); // use yet another value from the header
    smb_shl(e, &e->a, 1); // multiply by 2 and use as yet another offset
    smb_set(e, &e->y, (uint8_t)e->a);

TerrLoop: // get one of the terrain rendering bit data
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(TerrainRenderBits + e->y)));
    smb_write(e, 0x00, e->a);
    smb_inc(e, &e->y); // increment Y and use as offset next time around
    smb_write(e, 0x01, e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CloudTypeOverride)); // skip if value here is zero
    if (e->z) goto NoCloud2;
    smb_compare(e, e->x, 0x00); // otherwise, check if we're doing the ceiling byte
    if (e->z) goto NoCloud2;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // if not, mask out all but d3
    smb_and(e, &e->a, (uint8_t)0b00001000);
    smb_write(e, 0x00, e->a);

NoCloud2: // start at beginning of bitmasks
    smb_set(e, &e->y, (uint8_t)0x00);

TerrBChk: // load bitmask, then perform AND on contents of first byte
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Bitmasks + e->y)));
    smb_bit(e, smb_read(e, (uint16_t)0x00));
    if (e->z) goto NextTBit;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x07));
    smb_write(e, (MetatileBuffer + e->x), e->a); // load terrain type metatile number and store into buffer here

NextTBit: // continue until end of buffer
    smb_inc(e, &e->x);
    smb_compare(e, e->x, 0x0d);
    if (e->z) goto RendBBuf;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType)); // check world type for underground area
    smb_compare(e, e->a, 0x02);
    if ((!e->z)) goto EndUChk;
    smb_compare(e, e->x, 0x0b);
    if ((!e->z)) goto EndUChk;
    smb_set(e, &e->a, (uint8_t)0x54); // old terrain type with ground level terrain type
    smb_write(e, 0x07, e->a);

EndUChk: // increment bitmasks offset in Y
    smb_inc(e, &e->y);
    smb_compare(e, e->y, 0x08);
    if ((!e->z)) goto TerrBChk;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x01));
    if ((!e->z)) goto TerrLoop;

RendBBuf: // do the area data loading routine now
    smb_push_ret(e, 69); goto ProcessAreaData; Return_69:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BlockBufferColumnPos));
    smb_push_ret(e, 70); goto GetBlockBufferAddr; Return_70: // get block buffer address from where we're at
    smb_set(e, &e->x, (uint8_t)0x00);
    smb_set(e, &e->y, (uint8_t)0x00); // init index regs and start at beginning of smaller buffer

ChkMTLow:
    smb_write(e, 0x00, e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MetatileBuffer + e->x))); // load stored metatile number
    smb_and(e, &e->a, (uint8_t)0b11000000); // mask out all but 2 MSB
    smb_shl(e, &e->a, 1);
    smb_rol(e, &e->a); // make %xx000000 into %000000xx
    smb_rol(e, &e->a);
    smb_set(e, &e->y, (uint8_t)e->a); // use as offset in Y
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MetatileBuffer + e->x))); // reload original unmasked value here
    smb_compare(e, e->a, smb_read(e, (uint16_t)(BlockBuffLowBounds + e->y))); // check for certain values depending on bits set
    if (e->c) goto StrBlock;
    smb_set(e, &e->a, (uint8_t)0x00); // if less, init value before storing

StrBlock: // get offset for block buffer
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_write(e, (smb_w(e, (uint16_t)0x06) + e->y), e->a); // store value into block buffer
    smb_set(e, &e->a, (uint8_t)e->y);
    e->c = (uint8_t)0; // add 16 (move down one row) to offset
    smb_add(e, &e->a, (uint8_t)0x10);
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_inc(e, &e->x); // increment column value
    smb_compare(e, e->x, 0x0d);
    if ((!e->c)) goto ChkMTLow;
    goto Return;

//------------------------------------------------------------------------

ProcessAreaData:
    smb_set(e, &e->x, (uint8_t)0x02); // start at the end of area object buffer

ProcADLoop:
    smb_write(e, ObjectOffset, e->x);
    smb_set(e, &e->a, (uint8_t)0x00); // reset flag
    smb_write(e, BehindAreaParserFlag, e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaDataOffset)); // get offset of area data pointer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y))); // get first byte of area object
    smb_compare(e, e->a, 0xfd); // if end-of-area, skip all this crap
    if (e->z) goto RdyDecode;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // check area object buffer flag
    if ((!e->n)) goto RdyDecode;
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y))); // get second byte of area object
    smb_shl(e, &e->a, 1); // check for page select bit (d7), branch if not set
    if ((!e->c)) goto Chk1Row13;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaObjectPageSel)); // check page select
    if ((!e->z)) goto Chk1Row13;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)AreaObjectPageSel, &tmp); smb_inc(e, p_tmp); } // if not already set, set it now
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)AreaObjectPageLoc, &tmp); smb_inc(e, p_tmp); } // and increment page location

Chk1Row13:
    smb_dec(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y))); // reread first byte of level object
    smb_and(e, &e->a, (uint8_t)0x0f); // mask out high nybble
    smb_compare(e, e->a, 0x0d); // row 13?
    if ((!e->z)) goto Chk1Row14;
    smb_inc(e, &e->y); // if so, reread second byte of level object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y)));
    smb_dec(e, &e->y); // decrement to get ready to read first byte
    smb_and(e, &e->a, (uint8_t)0b01000000); // check for d6 set (if not, object is page control)
    if ((!e->z)) goto CheckRear;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaObjectPageSel)); // if page select is set, do not reread
    if ((!e->z)) goto CheckRear;
    smb_inc(e, &e->y); // if d6 not set, reread second byte
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y)));
    smb_and(e, &e->a, (uint8_t)0b00011111); // mask out all but 5 LSB and store in page control
    smb_write(e, AreaObjectPageLoc, e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)AreaObjectPageSel, &tmp); smb_inc(e, p_tmp); } // increment page select
    goto NextAObj;

Chk1Row14: // row 14?
    smb_compare(e, e->a, 0x0e);
    if ((!e->z)) goto CheckRear;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BackloadingFlag)); // check flag for saved page number and branch if set
    if ((!e->z)) goto RdyDecode;

CheckRear: // check to see if current page of level object is
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaObjectPageLoc));
    smb_compare(e, e->a, smb_read(e, (uint16_t)CurrentPageLoc)); // behind current page of renderer
    if ((!e->c)) goto SetBehind;

RdyDecode: // do sub and do not turn on flag
    smb_push_ret(e, 71); goto DecodeAreaData; Return_71:
    goto ChkLength;

SetBehind: // turn on flag if object is behind renderer
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)BehindAreaParserFlag, &tmp); smb_inc(e, p_tmp); }

NextAObj: // increment buffer offset and move on
    smb_push_ret(e, 72); goto IncAreaObjOffset; Return_72:

ChkLength: // get buffer offset
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // check object length for anything stored here
    if (e->n) goto ProcLoopb;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(AreaObjectLength + e->x), &tmp); smb_dec(e, p_tmp); } // otherwise decrement length or get rid of it

ProcLoopb: // decrement buffer offset
    smb_dec(e, &e->x);
    if ((!e->n)) goto ProcADLoop;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BehindAreaParserFlag)); // check for flag set if objects were behind renderer
    if ((!e->z)) goto ProcessAreaData;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BackloadingFlag)); // check for flag set if starting right of page $00
    if ((!e->z)) goto ProcessAreaData;

EndAParse:
    goto Return;

//------------------------------------------------------------------------

IncAreaObjOffset:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)AreaDataOffset, &tmp); smb_inc(e, p_tmp); } // increment offset of level pointer
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)AreaDataOffset, &tmp); smb_inc(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)0x00); // reset page select
    smb_write(e, AreaObjectPageSel, e->a);
    goto Return;

//------------------------------------------------------------------------

DecodeAreaData:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // check current buffer flag
    if (e->n) goto Chk1stB;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(AreaObjOffsetBuffer + e->x))); // if not, get offset from buffer

Chk1stB: // load offset of 16 for special row 15
    smb_set(e, &e->x, (uint8_t)0x10);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y))); // get first byte of level object again
    smb_compare(e, e->a, 0xfd);
    if (e->z) goto EndAParse;
    smb_and(e, &e->a, (uint8_t)0x0f); // otherwise, mask out low nybble
    smb_compare(e, e->a, 0x0f); // row 15?
    if (e->z) goto ChkRow14;
    smb_set(e, &e->x, (uint8_t)0x08); // otherwise load offset of 8 for special row 12
    smb_compare(e, e->a, 0x0c); // row 12?
    if (e->z) goto ChkRow14;
    smb_set(e, &e->x, (uint8_t)0x00); // otherwise nullify value by default

ChkRow14: // store whatever value we just loaded here
    smb_write(e, 0x07, e->x);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get object offset again
    smb_compare(e, e->a, 0x0e); // row 14?
    if ((!e->z)) goto ChkRow13;
    smb_set(e, &e->a, (uint8_t)0x00); // if so, load offset with $00
    smb_write(e, 0x07, e->a);
    smb_set(e, &e->a, (uint8_t)0x2e); // and load A with another value
    if ((!e->z)) goto NormObj;

ChkRow13: // row 13?
    smb_compare(e, e->a, 0x0d);
    if ((!e->z)) goto ChkSRows;
    smb_set(e, &e->a, (uint8_t)0x22); // if so, load offset with 34
    smb_write(e, 0x07, e->a);
    smb_inc(e, &e->y); // get next byte
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y)));
    smb_and(e, &e->a, (uint8_t)0b01000000); // mask out all but d6 (page control obj bit)
    if (e->z) goto LeavePar;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y))); // otherwise, get byte again
    smb_and(e, &e->a, (uint8_t)0b01111111); // mask out d7
    smb_compare(e, e->a, 0x4b); // check for loop command in low nybble
    if ((!e->z)) goto Mask2MSB;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)LoopCommand, &tmp); smb_inc(e, p_tmp); } // if loop command, set loop command flag

Mask2MSB: // mask out d7 and d6
    smb_and(e, &e->a, (uint8_t)0b00111111);
    goto NormObj; // and jump

ChkSRows: // row 12-15?
    smb_compare(e, e->a, 0x0c);
    if (e->c) goto SpecObj;
    smb_inc(e, &e->y); // if not, get second byte of level object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y)));
    smb_and(e, &e->a, (uint8_t)0b01110000); // mask out all but d6-d4
    if ((!e->z)) goto LrgObj;
    smb_set(e, &e->a, (uint8_t)0x16);
    smb_write(e, 0x07, e->a); // otherwise set offset of 24 for small object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y))); // reload second byte of level object
    smb_and(e, &e->a, (uint8_t)0b00001111); // mask out higher nybble and jump
    goto NormObj;

LrgObj: // store value here (branch for large objects)
    smb_write(e, 0x00, e->a);
    smb_compare(e, e->a, 0x70); // check for vertical pipe object
    if ((!e->z)) goto NotWPipe;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y))); // if not, reload second byte
    smb_and(e, &e->a, (uint8_t)0b00001000); // mask out all but d3 (usage control bit)
    if (e->z) goto NotWPipe;
    smb_set(e, &e->a, (uint8_t)0x00); // otherwise, nullify value for warp pipe
    smb_write(e, 0x00, e->a);

NotWPipe: // get value and jump ahead
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    goto MoveAOId;

SpecObj: // branch here for rows 12-15
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y)));
    smb_and(e, &e->a, (uint8_t)0b01110000); // get next byte and mask out all but d6-d4

MoveAOId: // move d6-d4 to lower nybble
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);

NormObj: // store value here (branch for small objects and rows 13 and 14)
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // is there something stored here already?
    if ((!e->n)) goto RunAObj;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaObjectPageLoc)); // otherwise check to see if the object we've loaded is on the
    smb_compare(e, e->a, smb_read(e, (uint16_t)CurrentPageLoc)); // same page as the renderer, and if so, branch
    if (e->z) goto InitRear;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaDataOffset)); // if not, get old offset of level pointer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y))); // and reload first byte
    smb_and(e, &e->a, (uint8_t)0b00001111);
    smb_compare(e, e->a, 0x0e); // row 14?
    if ((!e->z)) goto LeavePar;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BackloadingFlag)); // if so, check backloading flag
    if ((!e->z)) goto StrAObj;

LeavePar:
    goto Return;

//------------------------------------------------------------------------

InitRear: // check backloading flag to see if it's been initialized
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BackloadingFlag));
    if (e->z) goto BackColC;
    smb_set(e, &e->a, (uint8_t)0x00); // if not, initialize both backloading and
    smb_write(e, BackloadingFlag, e->a); // behind-renderer flags and leave
    smb_write(e, BehindAreaParserFlag, e->a);
    smb_write(e, ObjectOffset, e->a);

LoopCmdE:
    goto Return;

//------------------------------------------------------------------------

BackColC: // get first byte again
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaDataOffset));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y)));
    smb_and(e, &e->a, (uint8_t)0b11110000); // mask out low nybble and move high to low
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_compare(e, e->a, smb_read(e, (uint16_t)CurrentColumnPos)); // is this where we're at?
    if ((!e->z)) goto LeavePar;

StrAObj: // if so, load area obj offset and store in buffer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaDataOffset));
    smb_write(e, (AreaObjOffsetBuffer + e->x), e->a);
    smb_push_ret(e, 73); goto IncAreaObjOffset; Return_73: // do sub to increment to next object data

RunAObj: // get stored value and add offset to it
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    e->c = (uint8_t)0; // then use the jump engine with current contents of A
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x07));
    switch (e->a)
    {
    case 0:
        goto VerticalPipe; // used by warp pipes
    case 1:
        goto AreaStyleObject;
    case 2:
        goto RowOfBricks;
    case 3:
        goto RowOfSolidBlocks;
    case 4:
        goto RowOfCoins;
    case 5:
        goto ColumnOfBricks;
    case 6:
        goto ColumnOfSolidBlocks;
    case 7:
        goto VerticalPipe; // used by decoration pipes
    case 8:
        goto Hole_Empty;
    case 9:
        goto PulleyRopeObject;
    case 10:
        goto Bridge_High;
    case 11:
        goto Bridge_Middle;
    case 12:
        goto Bridge_Low;
    case 13:
        goto Hole_Water;
    case 14:
        goto QuestionBlockRow_High;
    case 15:
        goto QuestionBlockRow_Low;
    case 16:
        goto EndlessRope;
    case 17:
        goto BalancePlatRope;
    case 18:
        goto CastleObject;
    case 19:
        goto StaircaseObject;
    case 20:
        goto ExitPipe;
    case 21:
        goto FlagBalls_Residual;
    case 22:
        goto QuestionBlock; // power-up
    case 23:
        goto QuestionBlock; // coin
    case 24:
        goto QuestionBlock; // hidden, coin
    case 25:
        goto Hidden1UpBlock; // hidden, 1-up
    case 26:
        goto BrickWithItem; // brick, power-up
    case 27:
        goto BrickWithItem; // brick, vine
    case 28:
        goto BrickWithItem; // brick, star
    case 29:
        goto BrickWithCoins; // brick, coins
    case 30:
        goto BrickWithItem; // brick, 1-up
    case 31:
        goto WaterPipe;
    case 32:
        goto EmptyBlock;
    case 33:
        goto Jumpspring;
    case 34:
        goto IntroPipe;
    case 35:
        goto FlagpoleObject;
    case 36:
        goto AxeObj;
    case 37:
        goto ChainObj;
    case 38:
        goto CastleBridgeObj;
    case 39:
        goto ScrollLockObject_Warp;
    case 40:
        goto ScrollLockObject;
    case 41:
        goto ScrollLockObject;
    case 42:
        goto AreaFrenzy; // flying cheep-cheeps
    case 43:
        goto AreaFrenzy; // bullet bills or swimming cheep-cheeps
    case 44:
        goto AreaFrenzy; // stop frenzy
    case 45:
        goto LoopCmdE;
    case 46:
        goto AlterAreaAttributes;
    }

AlterAreaAttributes:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(AreaObjOffsetBuffer + e->x))); // load offset for level object data saved in buffer
    smb_inc(e, &e->y); // load second byte
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y)));
    smb_pha(e); // save in stack for now
    smb_and(e, &e->a, (uint8_t)0b01000000);
    if ((!e->z)) goto Alter2;
    smb_pla(e);
    smb_pha(e); // pull and push offset to copy to A
    smb_and(e, &e->a, (uint8_t)0b00001111); // mask out high nybble and store as
    smb_write(e, TerrainControl, e->a); // new terrain height type bits
    smb_pla(e);
    smb_and(e, &e->a, (uint8_t)0b00110000); // pull and mask out all but d5 and d4
    smb_shr(e, &e->a, 1); // move bits to lower nybble and store
    smb_shr(e, &e->a, 1); // as new background scenery bits
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_write(e, BackgroundScenery, e->a); // then leave
    goto Return;

//------------------------------------------------------------------------

Alter2:
    smb_pla(e);
    smb_and(e, &e->a, (uint8_t)0b00000111); // mask out all but 3 LSB
    smb_compare(e, e->a, 0x04); // if four or greater, set color control bits
    if ((!e->c)) goto SetFore;
    smb_write(e, BackgroundColorCtrl, e->a);
    smb_set(e, &e->a, (uint8_t)0x00);

SetFore: // otherwise set new foreground scenery bits
    smb_write(e, ForegroundScenery, e->a);
    goto Return;

//------------------------------------------------------------------------

ScrollLockObject_Warp:
    smb_set(e, &e->x, (uint8_t)0x04); // load value of 4 for game text routine as default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // warp zone (4-3-2), then check world number
    if (e->z) goto WarpNum;
    smb_inc(e, &e->x); // if world number > 1, increment for next warp zone (5)
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType)); // check area type
    smb_dec(e, &e->y);
    if ((!e->z)) goto WarpNum;
    smb_inc(e, &e->x); // (8-7-6) and move on

WarpNum:
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_write(e, WarpZoneControl, e->a); // store number here to be used by warp zone routine
    smb_push_ret(e, 74); goto WriteGameText; Return_74: // print text and warp zone numbers
    smb_set(e, &e->a, (uint8_t)PiranhaPlant);
    smb_push_ret(e, 75); goto KillEnemies; Return_75: // load identifier for piranha plants and do sub

ScrollLockObject:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScrollLock)); // invert scroll lock to turn it on
    smb_xor(e, &e->a, (uint8_t)0b00000001);
    smb_write(e, ScrollLock, e->a);
    goto Return;

//------------------------------------------------------------------------

KillEnemies:
    smb_write(e, 0x00, e->a); // store identifier here
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_set(e, &e->x, (uint8_t)0x04); // check for identifier in enemy object buffer

KillELoop:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->y, smb_read(e, (uint16_t)0x00)); // if not found, branch
    if ((!e->z)) goto NoKillE;
    smb_write(e, (Enemy_Flag + e->x), e->a); // if found, deactivate enemy object flag

NoKillE: // do this until all slots are checked
    smb_dec(e, &e->x);
    if ((!e->n)) goto KillELoop;
    goto Return;

//------------------------------------------------------------------------

AreaFrenzy: // use area object identifier bit as offset
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((FrenzyIDData - 8) + e->x))); // note that it starts at 8, thus weird address here
    smb_set(e, &e->y, (uint8_t)0x05);

FreCompLoop: // check regular slots of enemy object buffer
    smb_dec(e, &e->y);
    if (e->n) goto ExitAFrenzy;
    smb_compare(e, e->a, smb_read(e, (uint16_t)(Enemy_ID + e->y))); // check for enemy object in buffer versus frenzy object
    if ((!e->z)) goto FreCompLoop;
    smb_set(e, &e->a, (uint8_t)0x00); // if enemy object already present, nullify queue and leave

ExitAFrenzy: // store enemy into frenzy queue
    smb_write(e, EnemyFrenzyQueue, e->a);
    goto Return;

//------------------------------------------------------------------------

AreaStyleObject:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaStyle)); // load level object style and jump to the right sub
    switch (e->a)
    {
    case 0:
        goto TreeLedge; // also used for cloud type levels
    case 1:
        goto MushroomLedge;
    case 2:
        goto BulletBillCannon;
    }

TreeLedge:
    smb_push_ret(e, 76); goto GetLrgObjAttrib; Return_76: // get row and length of green ledge
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // check length counter for expiration
    if (e->z) goto EndTreeL;
    if ((!e->n)) goto MidTreeL;
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_write(e, (AreaObjectLength + e->x), e->a); // store lower nybble into buffer flag as length of ledge
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPageLoc));
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentColumnPos)); // are we at the start of the level?
    if (e->z) goto MidTreeL;
    smb_set(e, &e->a, (uint8_t)0x16); // render start of tree ledge
    goto NoUnder;

MidTreeL:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x07));
    smb_set(e, &e->a, (uint8_t)0x17); // render middle of tree ledge
    smb_write(e, (MetatileBuffer + e->x), e->a); // note that this is also used if ledge position is
    smb_set(e, &e->a, (uint8_t)0x4c); // at the start of level for continuous effect
    goto AllUnder; // now render the part underneath

EndTreeL: // render end of tree ledge
    smb_set(e, &e->a, (uint8_t)0x18);
    goto NoUnder;

MushroomLedge:
    smb_push_ret(e, 77); goto ChkLrgObjLength; Return_77: // get shroom dimensions
    smb_write(e, 0x06, e->y); // store length here for now
    if ((!e->c)) goto EndMushL;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // divide length by 2 and store elsewhere
    smb_shr(e, &e->a, 1);
    smb_write(e, (MushroomLedgeHalfLen + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x19); // render start of mushroom
    goto NoUnder;

EndMushL: // if at the end, render end of mushroom
    smb_set(e, &e->a, (uint8_t)0x1b);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x)));
    if (e->z) goto NoUnder;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MushroomLedgeHalfLen + e->x))); // get divided length and store where length
    smb_write(e, 0x06, e->a); // was stored originally
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x07));
    smb_set(e, &e->a, (uint8_t)0x1a);
    smb_write(e, (MetatileBuffer + e->x), e->a); // render middle of mushroom
    smb_compare(e, e->y, smb_read(e, (uint16_t)0x06)); // are we smack dab in the center?
    if ((!e->z)) goto MushLExit;
    smb_inc(e, &e->x);
    smb_set(e, &e->a, (uint8_t)0x4f);
    smb_write(e, (MetatileBuffer + e->x), e->a); // render stem top of mushroom underneath the middle
    smb_set(e, &e->a, (uint8_t)0x50);

AllUnder:
    smb_inc(e, &e->x);
    smb_set(e, &e->y, (uint8_t)0x0f); // set $0f to render all way down
    goto RenderUnderPart; // now render the stem of mushroom

NoUnder: // load row of ledge
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x07));
    smb_set(e, &e->y, (uint8_t)0x00); // set 0 for no bottom on this part
    goto RenderUnderPart;

PulleyRopeObject:
    smb_push_ret(e, 78); goto ChkLrgObjLength; Return_78: // get length of pulley/rope object
    smb_set(e, &e->y, (uint8_t)0x00); // initialize metatile offset
    if (e->c) goto RenderPul;
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // if not at the end, render rope
    if ((!e->z)) goto RenderPul;
    smb_inc(e, &e->y); // otherwise render right pulley

RenderPul:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PulleyRopeMetatiles + e->y)));
    smb_write(e, MetatileBuffer, e->a); // render at the top of the screen

MushLExit: // and leave
    goto Return;

//------------------------------------------------------------------------

CastleObject:
    smb_push_ret(e, 79); goto GetLrgObjAttrib; Return_79: // save lower nybble as starting row
    smb_write(e, 0x07, e->y); // if starting row is above $0a, game will crash!!!
    smb_set(e, &e->y, (uint8_t)0x04);
    smb_push_ret(e, 80); goto ChkLrgObjFixedLength; Return_80: // load length of castle if not already loaded
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_pha(e); // save obj buffer offset to stack
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // use current length as offset for castle data
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x07)); // begin at starting row
    smb_set(e, &e->a, (uint8_t)0x0b);
    smb_write(e, 0x06, e->a); // load upper limit of number of rows to print

CRendLoop: // load current byte using offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(CastleMetatiles + e->y)));
    smb_write(e, (MetatileBuffer + e->x), e->a);
    smb_inc(e, &e->x); // store in buffer and increment buffer offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x06));
    if (e->z) goto ChkCFloor;
    smb_inc(e, &e->y); // if not, increment column-wise
    smb_inc(e, &e->y); // to byte in next row
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x06, &tmp); smb_dec(e, p_tmp); } // move closer to upper limit

ChkCFloor: // have we reached the row just before floor?
    smb_compare(e, e->x, 0x0b);
    if ((!e->z)) goto CRendLoop;
    smb_pla(e);
    smb_set(e, &e->x, (uint8_t)e->a); // get obj buffer offset from before
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPageLoc));
    if (e->z) goto ExitCastle;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // check length
    smb_compare(e, e->a, 0x01); // if length almost about to expire, put brick at floor
    if (e->z) goto PlayerStop;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x07)); // check starting row for tall castle ($00)
    if ((!e->z)) goto NotTall;
    smb_compare(e, e->a, 0x03); // if found, then check to see if we're at the second column
    if (e->z) goto PlayerStop;

NotTall: // if not tall castle, check to see if we're at the third column
    smb_compare(e, e->a, 0x02);
    if ((!e->z)) goto ExitCastle;
    smb_push_ret(e, 81); goto GetAreaObjXPosition; Return_81: // otherwise, obtain and save horizontal pixel coordinate
    smb_pha(e);
    smb_push_ret(e, 82); goto FindEmptyEnemySlot; Return_82: // find an empty place on the enemy object buffer
    smb_pla(e);
    smb_write(e, (Enemy_X_Position + e->x), e->a); // then write horizontal coordinate for star flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPageLoc));
    smb_write(e, (Enemy_PageLoc + e->x), e->a); // set page location for star flag
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_Y_HighPos + e->x), e->a); // set vertical high byte
    smb_write(e, (Enemy_Flag + e->x), e->a); // set flag for buffer
    smb_set(e, &e->a, (uint8_t)0x90);
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // set vertical coordinate
    smb_set(e, &e->a, (uint8_t)StarFlagObject); // set star flag value in buffer itself
    smb_write(e, (Enemy_ID + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

PlayerStop: // put brick at floor to stop player at end of level
    smb_set(e, &e->y, (uint8_t)0x52);
    smb_write(e, (MetatileBuffer + 10), e->y); // this is only done if we're on the second column

ExitCastle:
    goto Return;

//------------------------------------------------------------------------

WaterPipe:
    smb_push_ret(e, 83); goto GetLrgObjAttrib; Return_83: // get row and lower nybble
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // get length (residual code, water pipe is 1 col thick)
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x07)); // get row
    smb_set(e, &e->a, (uint8_t)0x6b);
    smb_write(e, (MetatileBuffer + e->x), e->a); // draw something here and below it
    smb_set(e, &e->a, (uint8_t)0x6c);
    smb_write(e, ((MetatileBuffer + 1) + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

IntroPipe:
    smb_set(e, &e->y, (uint8_t)0x03); // check if length set, if not set, set it
    smb_push_ret(e, 84); goto ChkLrgObjFixedLength; Return_84:
    smb_set(e, &e->y, (uint8_t)0x0a); // set fixed value and render the sideways part
    smb_push_ret(e, 85); goto RenderSidewaysPipe; Return_85:
    if (e->c) goto NoBlankP;
    smb_set(e, &e->x, (uint8_t)0x06); // blank everything above the vertical pipe part

VPipeSectLoop: // all the way to the top of the screen
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (MetatileBuffer + e->x), e->a); // because otherwise it will look like exit pipe
    smb_dec(e, &e->x);
    if ((!e->n)) goto VPipeSectLoop;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(VerticalPipeData + e->y))); // draw the end of the vertical pipe part
    smb_write(e, (MetatileBuffer + 7), e->a);

NoBlankP:
    goto Return;

//------------------------------------------------------------------------

ExitPipe:
    smb_set(e, &e->y, (uint8_t)0x03); // check if length set, if not set, set it
    smb_push_ret(e, 86); goto ChkLrgObjFixedLength; Return_86:
    smb_push_ret(e, 87); goto GetLrgObjAttrib; Return_87: // get vertical length, then plow on through RenderSidewaysPipe

RenderSidewaysPipe:
    smb_dec(e, &e->y); // decrement twice to make room for shaft at bottom
    smb_dec(e, &e->y); // and store here for now as vertical length
    smb_write(e, 0x05, e->y);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // get length left over and store here
    smb_write(e, 0x06, e->y);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x05)); // get vertical length plus one, use as buffer offset
    smb_inc(e, &e->x);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SidePipeShaftData + e->y))); // check for value $00 based on horizontal offset
    smb_compare(e, e->a, 0x00);
    if (e->z) goto DrawSidePart;
    smb_set(e, &e->x, (uint8_t)0x00);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x05)); // init buffer offset and get vertical length
    smb_push_ret(e, 88); goto RenderUnderPart; Return_88: // and render vertical shaft using tile number in A
    e->c = (uint8_t)0; // clear carry flag to be used by IntroPipe

DrawSidePart: // render side pipe part at the bottom
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x06));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SidePipeTopPart + e->y)));
    smb_write(e, (MetatileBuffer + e->x), e->a); // note that the pipe parts are stored
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SidePipeBottomPart + e->y))); // backwards horizontally
    smb_write(e, ((MetatileBuffer + 1) + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

VerticalPipe:
    smb_push_ret(e, 89); goto GetPipeHeight; Return_89:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // check to see if value was nullified earlier
    if (e->z) goto WarpPipe;
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_inc(e, &e->y); // add four if usage control bit was not set

WarpPipe: // save value in stack
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_pha(e);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaNumber));
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // if at world 1-1, do not add piranha plant ever
    if (e->z) goto DrawPipe;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // if on second column of pipe, branch
    if (e->z) goto DrawPipe;
    smb_push_ret(e, 90); goto FindEmptyEnemySlot; Return_90: // check for an empty moving data buffer space
    if (e->c) goto DrawPipe;
    smb_push_ret(e, 91); goto GetAreaObjXPosition; Return_91: // get horizontal pixel coordinate
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // add eight to put the piranha plant in the center
    smb_write(e, (Enemy_X_Position + e->x), e->a); // store as enemy's horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPageLoc)); // add carry to current page number
    smb_add(e, &e->a, (uint8_t)0x00);
    smb_write(e, (Enemy_PageLoc + e->x), e->a); // store as enemy's page coordinate
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_Y_HighPos + e->x), e->a);
    smb_write(e, (Enemy_Flag + e->x), e->a); // activate enemy flag
    smb_push_ret(e, 92); goto GetAreaObjYPosition; Return_92: // get piranha plant's vertical coordinate and store here
    smb_write(e, (Enemy_Y_Position + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)PiranhaPlant); // write piranha plant's value into buffer
    smb_write(e, (Enemy_ID + e->x), e->a);
    smb_push_ret(e, 93); goto InitPiranhaPlant; Return_93:

DrawPipe: // get value saved earlier and use as Y
    smb_pla(e);
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x07)); // get buffer offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(VerticalPipeData + e->y))); // draw the appropriate pipe with the Y we loaded earlier
    smb_write(e, (MetatileBuffer + e->x), e->a); // render the top of the pipe
    smb_inc(e, &e->x);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((VerticalPipeData + 2) + e->y))); // render the rest of the pipe
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x06)); // subtract one from length and render the part underneath
    smb_dec(e, &e->y);
    goto RenderUnderPart;

GetPipeHeight:
    smb_set(e, &e->y, (uint8_t)0x01); // check for length loaded, if not, load
    smb_push_ret(e, 94); goto ChkLrgObjFixedLength; Return_94: // pipe length of 2 (horizontal)
    smb_push_ret(e, 95); goto GetLrgObjAttrib; Return_95:
    smb_set(e, &e->a, (uint8_t)e->y); // get saved lower nybble as height
    smb_and(e, &e->a, (uint8_t)0x07); // save only the three lower bits as
    smb_write(e, 0x06, e->a); // vertical length, then load Y with
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // length left over
    goto Return;

//------------------------------------------------------------------------

FindEmptyEnemySlot:
    smb_set(e, &e->x, (uint8_t)0x00); // start at first enemy slot

EmptyChkLoop: // clear carry flag by default
    e->c = (uint8_t)0;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->x))); // check enemy buffer for nonzero
    if (e->z) goto ExitEmptyChk;
    smb_inc(e, &e->x);
    smb_compare(e, e->x, 0x05); // if nonzero, check next value
    if ((!e->z)) goto EmptyChkLoop;

ExitEmptyChk: // if all values nonzero, carry flag is set
    goto Return;

//------------------------------------------------------------------------

Hole_Water:
    smb_push_ret(e, 96); goto ChkLrgObjLength; Return_96: // get low nybble and save as length
    smb_set(e, &e->a, (uint8_t)0x86); // render waves
    smb_write(e, (MetatileBuffer + 10), e->a);
    smb_set(e, &e->x, (uint8_t)0x0b);
    smb_set(e, &e->y, (uint8_t)0x01); // now render the water underneath
    smb_set(e, &e->a, (uint8_t)0x87);
    goto RenderUnderPart;

QuestionBlockRow_High:
    smb_set(e, &e->a, (uint8_t)0x03); // start on the fourth row
    goto Skip_1;

QuestionBlockRow_Low:
    smb_set(e, &e->a, (uint8_t)0x07); // start on the eighth row
Skip_1:
    smb_pha(e); // save whatever row to the stack for now
    smb_push_ret(e, 97); goto ChkLrgObjLength; Return_97: // get low nybble and save as length
    smb_pla(e);
    smb_set(e, &e->x, (uint8_t)e->a); // render question boxes with coins
    smb_set(e, &e->a, (uint8_t)0xc0);
    smb_write(e, (MetatileBuffer + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

Bridge_High:
    smb_set(e, &e->a, (uint8_t)0x06); // start on the seventh row from top of screen
    goto Skip_2;

Bridge_Middle:
    smb_set(e, &e->a, (uint8_t)0x07); // start on the eighth row
Skip_2:
    goto Skip_3;

Bridge_Low:
    smb_set(e, &e->a, (uint8_t)0x09); // start on the tenth row
Skip_3:
    smb_pha(e); // save whatever row to the stack for now
    smb_push_ret(e, 98); goto ChkLrgObjLength; Return_98: // get low nybble and save as length
    smb_pla(e);
    smb_set(e, &e->x, (uint8_t)e->a); // render bridge railing
    smb_set(e, &e->a, (uint8_t)0x0b);
    smb_write(e, (MetatileBuffer + e->x), e->a);
    smb_inc(e, &e->x);
    smb_set(e, &e->y, (uint8_t)0x00); // now render the bridge itself
    smb_set(e, &e->a, (uint8_t)0x63);
    goto RenderUnderPart;

FlagBalls_Residual:
    smb_push_ret(e, 99); goto GetLrgObjAttrib; Return_99: // get low nybble from object byte
    smb_set(e, &e->x, (uint8_t)0x02); // render flag balls on third row from top
    smb_set(e, &e->a, (uint8_t)0x6d); // of screen downwards based on low nybble
    goto RenderUnderPart;

FlagpoleObject:
    smb_set(e, &e->a, (uint8_t)0x24); // render flagpole ball on top
    smb_write(e, MetatileBuffer, e->a);
    smb_set(e, &e->x, (uint8_t)0x01); // now render the flagpole shaft
    smb_set(e, &e->y, (uint8_t)0x08);
    smb_set(e, &e->a, (uint8_t)0x25);
    smb_push_ret(e, 100); goto RenderUnderPart; Return_100:
    smb_set(e, &e->a, (uint8_t)0x61); // render solid block at the bottom
    smb_write(e, (MetatileBuffer + 10), e->a);
    smb_push_ret(e, 101); goto GetAreaObjXPosition; Return_101:
    e->c = (uint8_t)1; // get pixel coordinate of where the flagpole is,
    smb_sub(e, &e->a, (uint8_t)0x08); // subtract eight pixels and use as horizontal
    smb_write(e, (Enemy_X_Position + 5), e->a); // coordinate for the flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPageLoc));
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow from page location and use as
    smb_write(e, (Enemy_PageLoc + 5), e->a); // page location for the flag
    smb_set(e, &e->a, (uint8_t)0x30);
    smb_write(e, (Enemy_Y_Position + 5), e->a); // set vertical coordinate for flag
    smb_set(e, &e->a, (uint8_t)0xb0);
    smb_write(e, FlagpoleFNum_Y_Pos, e->a); // set initial vertical coordinate for flagpole's floatey number
    smb_set(e, &e->a, (uint8_t)FlagpoleFlagObject);
    smb_write(e, (Enemy_ID + 5), e->a); // set flag identifier, note that identifier and coordinates
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_Flag + 5), &tmp); smb_inc(e, p_tmp); } // use last space in enemy object buffer
    goto Return;

//------------------------------------------------------------------------

EndlessRope:
    smb_set(e, &e->x, (uint8_t)0x00); // render rope from the top to the bottom of screen
    smb_set(e, &e->y, (uint8_t)0x0f);
    goto DrawRope;

BalancePlatRope:
    smb_set(e, &e->a, (uint8_t)e->x); // save object buffer offset for now
    smb_pha(e);
    smb_set(e, &e->x, (uint8_t)0x01); // blank out all from second row to the bottom
    smb_set(e, &e->y, (uint8_t)0x0f); // with blank used for balance platform rope
    smb_set(e, &e->a, (uint8_t)0x44);
    smb_push_ret(e, 102); goto RenderUnderPart; Return_102:
    smb_pla(e); // get back object buffer offset
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_push_ret(e, 103); goto GetLrgObjAttrib; Return_103: // get vertical length from lower nybble
    smb_set(e, &e->x, (uint8_t)0x01);

DrawRope: // render the actual rope
    smb_set(e, &e->a, (uint8_t)0x40);
    goto RenderUnderPart;

RowOfCoins:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType)); // get area type
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(CoinMetatileData + e->y))); // load appropriate coin metatile
    goto GetRow;

CastleBridgeObj:
    smb_set(e, &e->y, (uint8_t)0x0c); // load length of 13 columns
    smb_push_ret(e, 104); goto ChkLrgObjFixedLength; Return_104:
    goto ChainObj;

AxeObj:
    smb_set(e, &e->a, (uint8_t)0x08); // load bowser's palette into sprite portion of palette
    smb_write(e, VRAM_Buffer_AddrCtrl, e->a);

ChainObj:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x00)); // get value loaded earlier from decoder
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)((C_ObjectRow - 2) + e->y))); // get appropriate row and metatile for object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((C_ObjectMetatile - 2) + e->y)));
    goto ColObj;

EmptyBlock:
    smb_push_ret(e, 105); goto GetLrgObjAttrib; Return_105: // get row location
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x07));
    smb_set(e, &e->a, (uint8_t)0xc4);

ColObj: // column length of 1
    smb_set(e, &e->y, (uint8_t)0x00);
    goto RenderUnderPart;

RowOfBricks:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType)); // load area type obtained from area offset pointer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CloudTypeOverride)); // check for cloud type override
    if (e->z) goto DrawBricks;
    smb_set(e, &e->y, (uint8_t)0x04); // if cloud type, override area type

DrawBricks: // get appropriate metatile
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BrickMetatiles + e->y)));
    goto GetRow; // and go render it

RowOfSolidBlocks:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType)); // load area type obtained from area offset pointer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SolidBlockMetatiles + e->y))); // get metatile

GetRow: // store metatile here
    smb_pha(e);
    smb_push_ret(e, 106); goto ChkLrgObjLength; Return_106: // get row number, load length

DrawRow:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x07));
    smb_set(e, &e->y, (uint8_t)0x00); // set vertical height of 1
    smb_pla(e);
    goto RenderUnderPart; // render object

ColumnOfBricks:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType)); // load area type obtained from area offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BrickMetatiles + e->y))); // get metatile (no cloud override as for row)
    goto GetRow2;

ColumnOfSolidBlocks:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType)); // load area type obtained from area offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SolidBlockMetatiles + e->y))); // get metatile

GetRow2: // save metatile to stack for now
    smb_pha(e);
    smb_push_ret(e, 107); goto GetLrgObjAttrib; Return_107: // get length and row
    smb_pla(e); // restore metatile
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x07)); // get starting row
    goto RenderUnderPart; // now render the column

BulletBillCannon:
    smb_push_ret(e, 108); goto GetLrgObjAttrib; Return_108: // get row and length of bullet bill cannon
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x07)); // start at first row
    smb_set(e, &e->a, (uint8_t)0x64); // render bullet bill cannon
    smb_write(e, (MetatileBuffer + e->x), e->a);
    smb_inc(e, &e->x);
    smb_dec(e, &e->y); // done yet?
    if (e->n) goto SetupCannon;
    smb_set(e, &e->a, (uint8_t)0x65); // if not, render middle part
    smb_write(e, (MetatileBuffer + e->x), e->a);
    smb_inc(e, &e->x);
    smb_dec(e, &e->y); // done yet?
    if (e->n) goto SetupCannon;
    smb_set(e, &e->a, (uint8_t)0x66); // if not, render bottom until length expires
    smb_push_ret(e, 109); goto RenderUnderPart; Return_109:

SetupCannon: // get offset for data used by cannons and whirlpools
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)Cannon_Offset));
    smb_push_ret(e, 110); goto GetAreaObjYPosition; Return_110: // get proper vertical coordinate for cannon
    smb_write(e, (Cannon_Y_Position + e->x), e->a); // and store it here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPageLoc));
    smb_write(e, (Cannon_PageLoc + e->x), e->a); // store page number for cannon here
    smb_push_ret(e, 111); goto GetAreaObjXPosition; Return_111: // get proper horizontal coordinate for cannon
    smb_write(e, (Cannon_X_Position + e->x), e->a); // and store it here
    smb_inc(e, &e->x);
    smb_compare(e, e->x, 0x06); // increment and check offset
    if ((!e->c)) goto StrCOffset;
    smb_set(e, &e->x, (uint8_t)0x00); // otherwise initialize it

StrCOffset: // save new offset and leave
    smb_write(e, Cannon_Offset, e->x);
    goto Return;

//------------------------------------------------------------------------

StaircaseObject:
    smb_push_ret(e, 112); goto ChkLrgObjLength; Return_112: // check and load length
    if ((!e->c)) goto NextStair;
    smb_set(e, &e->a, (uint8_t)0x09); // start past the end for the bottom
    smb_write(e, StaircaseControl, e->a); // of the staircase

NextStair: // move onto next step (or first if starting)
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)StaircaseControl, &tmp); smb_dec(e, p_tmp); }
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)StaircaseControl));
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(StaircaseRowData + e->y))); // get starting row and height to render
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(StaircaseHeightData + e->y)));
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)0x61); // now render solid block staircase
    goto RenderUnderPart;

Jumpspring:
    smb_push_ret(e, 113); goto GetLrgObjAttrib; Return_113:
    smb_push_ret(e, 114); goto FindEmptyEnemySlot; Return_114: // find empty space in enemy object buffer
    smb_push_ret(e, 115); goto GetAreaObjXPosition; Return_115: // get horizontal coordinate for jumpspring
    smb_write(e, (Enemy_X_Position + e->x), e->a); // and store
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPageLoc)); // store page location of jumpspring
    smb_write(e, (Enemy_PageLoc + e->x), e->a);
    smb_push_ret(e, 116); goto GetAreaObjYPosition; Return_116: // get vertical coordinate for jumpspring
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // and store
    smb_write(e, (Jumpspring_FixedYPos + e->x), e->a); // store as permanent coordinate here
    smb_set(e, &e->a, (uint8_t)JumpspringObject);
    smb_write(e, (Enemy_ID + e->x), e->a); // write jumpspring object to enemy object buffer
    smb_set(e, &e->y, (uint8_t)0x01);
    smb_write(e, (Enemy_Y_HighPos + e->x), e->y); // store vertical high byte
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_Flag + e->x), &tmp); smb_inc(e, p_tmp); } // set flag for enemy object buffer
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x07));
    smb_set(e, &e->a, (uint8_t)0x67); // draw metatiles in two rows where jumpspring is
    smb_write(e, (MetatileBuffer + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x68);
    smb_write(e, ((MetatileBuffer + 1) + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

Hidden1UpBlock:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Hidden1UpFlag)); // if flag not set, do not render object
    if (e->z) goto ExitDecBlock;
    smb_set(e, &e->a, (uint8_t)0x00); // if set, init for the next one
    smb_write(e, Hidden1UpFlag, e->a);
    goto BrickWithItem; // jump to code shared with unbreakable bricks

QuestionBlock:
    smb_push_ret(e, 117); goto GetAreaObjectID; Return_117: // get value from level decoder routine
    goto DrawQBlk; // go to render it

BrickWithCoins:
    smb_set(e, &e->a, (uint8_t)0x00); // initialize multi-coin timer flag
    smb_write(e, BrickCoinTimerFlag, e->a);

BrickWithItem:
    smb_push_ret(e, 118); goto GetAreaObjectID; Return_118: // save area object ID
    smb_write(e, 0x07, e->y);
    smb_set(e, &e->a, (uint8_t)0x00); // load default adder for bricks with lines
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType)); // check level type for ground level
    smb_dec(e, &e->y);
    if (e->z) goto BWithL;
    smb_set(e, &e->a, (uint8_t)0x05); // otherwise use adder for bricks without lines

BWithL: // add object ID to adder
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x07));
    smb_set(e, &e->y, (uint8_t)e->a); // use as offset for metatile

DrawQBlk: // get appropriate metatile for brick (question block
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BrickQBlockMetatiles + e->y)));
    smb_pha(e); // if branched to here from question block routine)
    smb_push_ret(e, 119); goto GetLrgObjAttrib; Return_119: // get row from location byte
    goto DrawRow; // now render the object

GetAreaObjectID:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // get value saved from area parser routine
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x00); // possibly residual code
    smb_set(e, &e->y, (uint8_t)e->a); // save to Y

ExitDecBlock:
    goto Return;

//------------------------------------------------------------------------

Hole_Empty:
    smb_push_ret(e, 120); goto ChkLrgObjLength; Return_120: // get lower nybble and save as length
    if ((!e->c)) goto NoWhirlP;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType)); // check for water type level
    if ((!e->z)) goto NoWhirlP;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)Whirlpool_Offset)); // get offset for data used by cannons and whirlpools
    smb_push_ret(e, 121); goto GetAreaObjXPosition; Return_121: // get proper vertical coordinate of where we're at
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x10); // subtract 16 pixels
    smb_write(e, (Whirlpool_LeftExtent + e->x), e->a); // store as left extent of whirlpool
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPageLoc)); // get page location of where we're at
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow
    smb_write(e, (Whirlpool_PageLoc + e->x), e->a); // save as page location of whirlpool
    smb_inc(e, &e->y);
    smb_inc(e, &e->y); // increment length by 2
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_shl(e, &e->a, 1); // multiply by 16 to get size of whirlpool
    smb_shl(e, &e->a, 1); // note that whirlpool will always be
    smb_shl(e, &e->a, 1); // two blocks bigger than actual size of hole
    smb_shl(e, &e->a, 1); // and extend one block beyond each edge
    smb_write(e, (Whirlpool_Length + e->x), e->a); // save size of whirlpool here
    smb_inc(e, &e->x);
    smb_compare(e, e->x, 0x05); // increment and check offset
    if ((!e->c)) goto StrWOffset;
    smb_set(e, &e->x, (uint8_t)0x00); // otherwise initialize it

StrWOffset: // save new offset here
    smb_write(e, Whirlpool_Offset, e->x);

NoWhirlP: // get appropriate metatile, then
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)AreaType));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(HoleMetatiles + e->x))); // render the hole proper
    smb_set(e, &e->x, (uint8_t)0x08);
    smb_set(e, &e->y, (uint8_t)0x0f); // start at ninth row and go to bottom, run RenderUnderPart

RenderUnderPart:
    smb_write(e, AreaObjectHeight, e->y); // store vertical length to render
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(MetatileBuffer + e->x))); // check current spot to see if there's something
    if (e->z) goto DrawThisRow;
    smb_compare(e, e->y, 0x17);
    if (e->z) goto WaitOneRow;
    smb_compare(e, e->y, 0x1a);
    if (e->z) goto WaitOneRow;
    smb_compare(e, e->y, 0xc0);
    if (e->z) goto DrawThisRow;
    smb_compare(e, e->y, 0xc0);
    if (e->c) goto WaitOneRow;
    smb_compare(e, e->y, 0x54);
    if ((!e->z)) goto DrawThisRow;
    smb_compare(e, e->a, 0x50);
    if (e->z) goto WaitOneRow;

DrawThisRow: // render contents of A from routine that called this
    smb_write(e, (MetatileBuffer + e->x), e->a);

WaitOneRow:
    smb_inc(e, &e->x);
    smb_compare(e, e->x, 0x0d); // stop rendering if we're at the bottom of the screen
    if (e->c) goto ExitUPartR;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaObjectHeight)); // decrement, and stop rendering if there is no more length
    smb_dec(e, &e->y);
    if ((!e->n)) goto RenderUnderPart;

ExitUPartR:
    goto Return;

//------------------------------------------------------------------------

ChkLrgObjLength:
    smb_push_ret(e, 122); goto GetLrgObjAttrib; Return_122: // get row location and size (length if branched to from here)

ChkLrgObjFixedLength:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaObjectLength + e->x))); // check for set length counter
    e->c = (uint8_t)0; // clear carry flag for not just starting
    if ((!e->n)) goto LenSet;
    smb_set(e, &e->a, (uint8_t)e->y); // save length into length counter
    smb_write(e, (AreaObjectLength + e->x), e->a);
    e->c = (uint8_t)1; // set carry flag if just starting

LenSet:
    goto Return;

//------------------------------------------------------------------------

GetLrgObjAttrib:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(AreaObjOffsetBuffer + e->x))); // get offset saved from area obj decoding routine
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y))); // get first byte of level object
    smb_and(e, &e->a, (uint8_t)0b00001111);
    smb_write(e, 0x07, e->a); // save row location
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y))); // get next byte, save lower nybble (length or height)
    smb_and(e, &e->a, (uint8_t)0b00001111); // as Y, then leave
    smb_set(e, &e->y, (uint8_t)e->a);
    goto Return;

//------------------------------------------------------------------------

GetAreaObjXPosition:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentColumnPos)); // multiply current offset where we're at by 16
    smb_shl(e, &e->a, 1); // to obtain horizontal pixel coordinate
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    goto Return;

//------------------------------------------------------------------------

GetAreaObjYPosition:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x07)); // multiply value by 16
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1); // this will give us the proper vertical pixel coordinate
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)32); // add 32 pixels for the status bar
    goto Return;

//------------------------------------------------------------------------

GetBlockBufferAddr:
    smb_pha(e); // take value of A, save
    smb_shr(e, &e->a, 1); // move high nybble to low
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_set(e, &e->y, (uint8_t)e->a); // use nybble as pointer to high byte
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((BlockBufferAddr + 2) + e->y))); // of indirect here
    smb_write(e, 0x07, e->a);
    smb_pla(e);
    smb_and(e, &e->a, (uint8_t)0b00001111); // pull from stack, mask out high nybble
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BlockBufferAddr + e->y))); // add to low byte
    smb_write(e, 0x06, e->a); // store here and leave
    goto Return;

//------------------------------------------------------------------------

LoadAreaPointer:
    smb_push_ret(e, 123); goto FindAreaPointer; Return_123: // find it and store it here
    smb_write(e, AreaPointer, e->a);

GetAreaType: // mask out all but d6 and d5
    smb_and(e, &e->a, (uint8_t)0b01100000);
    smb_shl(e, &e->a, 1);
    smb_rol(e, &e->a);
    smb_rol(e, &e->a);
    smb_rol(e, &e->a); // make %0xx00000 into %000000xx
    smb_write(e, AreaType, e->a); // save 2 MSB as area type
    goto Return;

//------------------------------------------------------------------------

FindAreaPointer:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // load offset from world variable
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(WorldAddrOffsets + e->y)));
    e->c = (uint8_t)0; // add area number used to find data
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaNumber));
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaAddrOffsets + e->y))); // from there we have our area pointer
    goto Return;

//------------------------------------------------------------------------

GetAreaDataAddrs:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaPointer)); // use 2 MSB for Y
    smb_push_ret(e, 124); goto GetAreaType; Return_124:
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaPointer)); // mask out all but 5 LSB
    smb_and(e, &e->a, (uint8_t)0b00011111);
    smb_write(e, AreaAddrsLOffset, e->a); // save as low offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyAddrHOffsets + e->y))); // load base value with 2 altered MSB,
    e->c = (uint8_t)0; // then add base value to 5 LSB, result
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaAddrsLOffset)); // becomes offset for level data
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyDataAddrLow + e->y))); // use offset to load pointer
    smb_write(e, EnemyDataLow, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyDataAddrHigh + e->y)));
    smb_write(e, EnemyDataHigh, e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType)); // use area type as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaDataHOffsets + e->y))); // do the same thing but with different base value
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaAddrsLOffset));
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaDataAddrLow + e->y))); // use this offset to load another pointer
    smb_write(e, AreaDataLow, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaDataAddrHigh + e->y)));
    smb_write(e, AreaDataHigh, e->a);
    smb_set(e, &e->y, (uint8_t)0x00); // load first byte of header
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y)));
    smb_pha(e); // save it to the stack for now
    smb_and(e, &e->a, (uint8_t)0b00000111); // save 3 LSB for foreground scenery or bg color control
    smb_compare(e, e->a, 0x04);
    if ((!e->c)) goto StoreFore;
    smb_write(e, BackgroundColorCtrl, e->a); // if 4 or greater, save value here as bg color control
    smb_set(e, &e->a, (uint8_t)0x00);

StoreFore: // if less, save value here as foreground scenery
    smb_write(e, ForegroundScenery, e->a);
    smb_pla(e); // pull byte from stack and push it back
    smb_pha(e);
    smb_and(e, &e->a, (uint8_t)0b00111000); // save player entrance control bits
    smb_shr(e, &e->a, 1); // shift bits over to LSBs
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_write(e, PlayerEntranceCtrl, e->a); // save value here as player entrance control
    smb_pla(e); // pull byte again but do not push it back
    smb_and(e, &e->a, (uint8_t)0b11000000); // save 2 MSB for game timer setting
    e->c = (uint8_t)0;
    smb_rol(e, &e->a); // rotate bits over to LSBs
    smb_rol(e, &e->a);
    smb_rol(e, &e->a);
    smb_write(e, GameTimerSetting, e->a); // save value here as game timer setting
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)AreaData) + e->y))); // load second byte of header
    smb_pha(e); // save to stack
    smb_and(e, &e->a, (uint8_t)0b00001111); // mask out all but lower nybble
    smb_write(e, TerrainControl, e->a);
    smb_pla(e); // pull and push byte to copy it to A
    smb_pha(e);
    smb_and(e, &e->a, (uint8_t)0b00110000); // save 2 MSB for background scenery type
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1); // shift bits to LSBs
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_write(e, BackgroundScenery, e->a); // save as background scenery
    smb_pla(e);
    smb_and(e, &e->a, (uint8_t)0b11000000);
    e->c = (uint8_t)0;
    smb_rol(e, &e->a); // rotate bits over to LSBs
    smb_rol(e, &e->a);
    smb_rol(e, &e->a);
    smb_compare(e, e->a, 0b00000011); // if set to 3, store here
    if ((!e->z)) goto StoreStyle;
    smb_write(e, CloudTypeOverride, e->a); // otherwise store value in other place
    smb_set(e, &e->a, (uint8_t)0x00);

StoreStyle:
    smb_write(e, AreaStyle, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaDataLow)); // increment area data address by 2 bytes
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x02);
    smb_write(e, AreaDataLow, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaDataHigh));
    smb_add(e, &e->a, (uint8_t)0x00);
    smb_write(e, AreaDataHigh, e->a);
    goto Return;

//------------------------------------------------------------------------

GameMode:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode_Task));
    switch (e->a)
    {
    case 0:
        goto InitializeArea;
    case 1:
        goto ScreenRoutines;
    case 2:
        goto SecondaryGameSetup;
    case 3:
        goto GameCoreRoutine;
    }

GameCoreRoutine:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)CurrentPlayer)); // get which player is on the screen
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SavedJoypadBits + e->x))); // use appropriate player's controller bits
    smb_write(e, SavedJoypadBits, e->a); // as the master controller bits
    smb_push_ret(e, 125); goto GameRoutines; Return_125: // execute one of many possible subs
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode_Task)); // check major task of operating mode
    smb_compare(e, e->a, 0x03); // if we are supposed to be here,
    if (e->c) goto GameEngine;
    goto Return;

//------------------------------------------------------------------------

GameEngine:
    smb_push_ret(e, 126); goto ProcFireball_Bubble; Return_126: // process fireballs and air bubbles
    smb_set(e, &e->x, (uint8_t)0x00);

ProcELoop: // put incremented offset in X as enemy object offset
    smb_write(e, ObjectOffset, e->x);
    smb_push_ret(e, 127); goto EnemiesAndLoopsCore; Return_127: // process enemy objects
    smb_push_ret(e, 128); goto FloateyNumbersRoutine; Return_128: // process floatey numbers
    smb_inc(e, &e->x);
    smb_compare(e, e->x, 0x06); // do these two subroutines until the whole buffer is done
    if ((!e->z)) goto ProcELoop;
    smb_push_ret(e, 129); goto GetPlayerOffscreenBits; Return_129: // get offscreen bits for player object
    smb_push_ret(e, 130); goto RelativePlayerPosition; Return_130: // get relative coordinates for player object
    smb_push_ret(e, 131); goto PlayerGfxHandler; Return_131: // draw the player
    smb_push_ret(e, 132); goto BlockObjMT_Updater; Return_132: // replace block objects with metatiles if necessary
    smb_set(e, &e->x, (uint8_t)0x01);
    smb_write(e, ObjectOffset, e->x); // set offset for second
    smb_push_ret(e, 133); goto BlockObjectsCore; Return_133: // process second block object
    smb_dec(e, &e->x);
    smb_write(e, ObjectOffset, e->x); // set offset for first
    smb_push_ret(e, 134); goto BlockObjectsCore; Return_134: // process first block object
    smb_push_ret(e, 135); goto MiscObjectsCore; Return_135: // process misc objects (hammer, jumping coins)
    smb_push_ret(e, 136); goto ProcessCannons; Return_136: // process bullet bill cannons
    smb_push_ret(e, 137); goto ProcessWhirlpools; Return_137: // process whirlpools
    smb_push_ret(e, 138); goto FlagpoleRoutine; Return_138: // process the flagpole
    smb_push_ret(e, 139); goto RunGameTimer; Return_139: // count down the game timer
    smb_push_ret(e, 140); goto ColorRotation; Return_140: // cycle one of the background colors
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos));
    smb_compare(e, e->a, 0x02); // if player is below the screen, don't bother with the music
    if ((!e->n)) goto NoChgMus;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)StarInvincibleTimer)); // if star mario invincibility timer at zero,
    if (e->z) goto ClrPlrPal;
    smb_compare(e, e->a, 0x04);
    if ((!e->z)) goto NoChgMus;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)IntervalTimerControl)); // if interval timer not yet expired,
    if ((!e->z)) goto NoChgMus;
    smb_push_ret(e, 141); goto GetAreaMusic; Return_141: // to re-attain appropriate level music

NoChgMus: // get invincibility timer
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)StarInvincibleTimer));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_compare(e, e->y, 0x08); // if timer still above certain point,
    if (e->c) goto CycleTwo;
    smb_shr(e, &e->a, 1); // otherwise, divide by 8 to cycle every eighth frame
    smb_shr(e, &e->a, 1);

CycleTwo: // if branched here, divide by 2 to cycle every other frame
    smb_shr(e, &e->a, 1);
    smb_push_ret(e, 142); goto CyclePlayerPalette; Return_142: // do sub to cycle the palette (note: shares fire flower code)
    goto SaveAB; // then skip this sub to finish up the game engine

ClrPlrPal: // do sub to clear player's palette bits in attributes
    smb_push_ret(e, 143); goto ResetPalStar; Return_143:

SaveAB: // save current A and B button
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)A_B_Buttons));
    smb_write(e, PreviousA_B_Buttons, e->a); // into temp variable to be used on next frame
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, Left_Right_Buttons, e->a); // nullify left and right buttons temp variable

UpdScrollVar:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer_AddrCtrl));
    smb_compare(e, e->a, 0x06); // if vram address controller set to 6 (one of two $0341s)
    if (e->z) goto ExitEng;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaParserTaskNum)); // otherwise check number of tasks
    if ((!e->z)) goto RunParser;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScrollThirtyTwo)); // get horizontal scroll in 0-31 or $00-$20 range
    smb_compare(e, e->a, 0x20); // check to see if exceeded $21
    if (e->n) goto ExitEng;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScrollThirtyTwo));
    smb_sub(e, &e->a, (uint8_t)0x20); // otherwise subtract $20 to set appropriately
    smb_write(e, ScrollThirtyTwo, e->a); // and store
    smb_set(e, &e->a, (uint8_t)0x00); // reset vram buffer offset used in conjunction with
    smb_write(e, VRAM_Buffer2_Offset, e->a); // level graphics buffer at $0341-$035f

RunParser: // update the name table with more level graphics
    smb_push_ret(e, 144); goto AreaParserTaskHandler; Return_144:

ExitEng: // and after all that, we're finally done!
    goto Return;

//------------------------------------------------------------------------

ScrollHandler:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Scroll)); // load value saved here
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Platform_X_Scroll)); // add value used by left/right platforms
    smb_write(e, Player_X_Scroll, e->a); // save as new value here to impose force on scroll
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScrollLock)); // check scroll lock flag
    if ((!e->z)) goto InitScrlAmt;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Pos_ForScroll));
    smb_compare(e, e->a, 0x50); // check player's horizontal screen position
    if ((!e->c)) goto InitScrlAmt;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SideCollisionTimer)); // if timer related to player's side collision
    if ((!e->z)) goto InitScrlAmt;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_X_Scroll)); // get value and decrement by one
    smb_dec(e, &e->y); // if value originally set to zero or otherwise
    if (e->n) goto InitScrlAmt;
    smb_inc(e, &e->y);
    smb_compare(e, e->y, 0x02); // if value $01, branch and do not decrement
    if ((!e->c)) goto ChkNearMid;
    smb_dec(e, &e->y); // otherwise decrement by one

ChkNearMid:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Pos_ForScroll));
    smb_compare(e, e->a, 0x70); // check player's horizontal screen position
    if ((!e->c)) goto ScrollScreen;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_X_Scroll)); // otherwise get original value undecremented

ScrollScreen:
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_write(e, ScrollAmount, e->a); // save value here
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScrollThirtyTwo)); // add to value already set here
    smb_write(e, ScrollThirtyTwo, e->a); // save as new value here
    smb_set(e, &e->a, (uint8_t)e->y);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_X_Pos)); // add to left side coordinate
    smb_write(e, ScreenLeft_X_Pos, e->a); // save as new left side coordinate
    smb_write(e, HorizontalScroll, e->a); // save here also
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_PageLoc));
    smb_add(e, &e->a, (uint8_t)0x00); // add carry to page location for left
    smb_write(e, ScreenLeft_PageLoc, e->a); // side of the screen
    smb_and(e, &e->a, (uint8_t)0x01); // get LSB of page location
    smb_write(e, 0x00, e->a); // save as temp variable for PPU register 1 mirror
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Mirror_PPU_CTRL_REG1)); // get PPU register 1 mirror
    smb_and(e, &e->a, (uint8_t)0b11111110); // save all bits except d0
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // get saved bit here and save in PPU register 1
    smb_write(e, Mirror_PPU_CTRL_REG1, e->a); // mirror to be used to set name table later
    smb_push_ret(e, 145); goto GetScreenPosition; Return_145: // figure out where the right side is
    smb_set(e, &e->a, (uint8_t)0x08);
    smb_write(e, ScrollIntervalTimer, e->a); // set scroll timer (residual, not used elsewhere)
    goto ChkPOffscr; // skip this part

InitScrlAmt:
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, ScrollAmount, e->a); // initialize value here

ChkPOffscr: // set X for player offset
    smb_set(e, &e->x, (uint8_t)0x00);
    smb_push_ret(e, 146); goto GetXOffscreenBits; Return_146: // get horizontal offscreen bits for player
    smb_write(e, 0x00, e->a); // save them here
    smb_set(e, &e->y, (uint8_t)0x00); // load default offset (left side)
    smb_shl(e, &e->a, 1); // if d7 of offscreen bits are set,
    if (e->c) goto KeepOnscr;
    smb_inc(e, &e->y); // otherwise use different offset (right side)
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_and(e, &e->a, (uint8_t)0b00100000); // check offscreen bits for d5 set
    if (e->z) goto InitPlatScrl;

KeepOnscr: // get left or right side coordinate based on offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ScreenEdge_X_Pos + e->y)));
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(X_SubtracterData + e->y))); // subtract amount based on offset
    smb_write(e, Player_X_Position, e->a); // store as player position to prevent movement further
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ScreenEdge_PageLoc + e->y))); // get left or right page location based on offset
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow
    smb_write(e, Player_PageLoc, e->a); // save as player's page location
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Left_Right_Buttons)); // check saved controller bits
    smb_compare(e, e->a, smb_read(e, (uint16_t)(OffscrJoypadBitsData + e->y))); // against bits based on offset
    if (e->z) goto InitPlatScrl;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, Player_X_Speed, e->a); // otherwise nullify horizontal speed of player

InitPlatScrl: // nullify platform force imposed on scroll
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, Platform_X_Scroll, e->a);
    goto Return;

//------------------------------------------------------------------------

GetScreenPosition:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_X_Pos)); // get coordinate of screen's left boundary
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0xff); // add 255 pixels
    smb_write(e, ScreenRight_X_Pos, e->a); // store as coordinate of screen's right boundary
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_PageLoc)); // get page number where left boundary is
    smb_add(e, &e->a, (uint8_t)0x00); // add carry from before
    smb_write(e, ScreenRight_PageLoc, e->a); // store as page number where right boundary is
    goto Return;

//------------------------------------------------------------------------

GameRoutines:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine)); // run routine based on number (a few of these routines are
    switch (e->a)
    {
    case 0:
        goto Entrance_GameTimerSetup;
    case 1:
        goto Vine_AutoClimb;
    case 2:
        goto SideExitPipeEntry;
    case 3:
        goto VerticalPipeEntry;
    case 4:
        goto FlagpoleSlide;
    case 5:
        goto PlayerEndLevel;
    case 6:
        goto PlayerLoseLife;
    case 7:
        goto PlayerEntrance;
    case 8:
        goto PlayerCtrlRoutine;
    case 9:
        goto PlayerChangeSize;
    case 10:
        goto PlayerInjuryBlink;
    case 11:
        goto PlayerDeath;
    case 12:
        goto PlayerFireFlower;
    } // merely placeholders as conditions for other routines)

PlayerEntrance:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AltEntranceControl)); // check for mode of alternate entry
    smb_compare(e, e->a, 0x02);
    if (e->z) goto EntrMode2;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // if vertical position above a certain
    smb_compare(e, e->y, 0x30); // point, nullify controller bits and continue
    if ((!e->c)) goto AutoControlPlayer;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerEntranceCtrl)); // check player entry bits from header
    smb_compare(e, e->a, 0x06);
    if (e->z) goto ChkBehPipe;
    smb_compare(e, e->a, 0x07); // otherwise branch to normal entry
    if ((!e->z)) goto PlayerRdy;

ChkBehPipe: // check for sprite attributes
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_SprAttrib));
    if ((!e->z)) goto IntroEntr;
    smb_set(e, &e->a, (uint8_t)0x01);
    goto AutoControlPlayer; // force player to walk to the right

IntroEntr: // execute sub to move player to the right
    smb_push_ret(e, 147); goto EnterSidePipe; Return_147:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)ChangeAreaTimer, &tmp); smb_dec(e, p_tmp); } // decrement timer for change of area
    if ((!e->z)) goto ExitEntr;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)DisableIntermediate, &tmp); smb_inc(e, p_tmp); } // set flag to skip world and lives display
    goto NextArea; // jump to increment to next area and set modes

EntrMode2: // if controller override bits set here,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)JoypadOverride));
    if ((!e->z)) goto VineEntr;
    smb_set(e, &e->a, (uint8_t)0xff); // otherwise, set value here then execute sub
    smb_push_ret(e, 148); goto MovePlayerYAxis; Return_148: // to move player upwards (note $ff = -1)
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // check to see if player is at a specific coordinate
    smb_compare(e, e->a, 0x91); // if player risen to a certain point (this requires pipes
    if ((!e->c)) goto PlayerRdy;
    goto Return; // to the last part, otherwise leave

//------------------------------------------------------------------------

VineEntr:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VineHeight));
    smb_compare(e, e->a, 0x60); // check vine height
    if ((!e->z)) goto ExitEntr;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // get player's vertical coordinate
    smb_compare(e, e->a, 0x99); // check player's vertical coordinate against preset value
    smb_set(e, &e->y, (uint8_t)0x00); // load default values to be written to
    smb_set(e, &e->a, (uint8_t)0x01); // this value moves player to the right off the vine
    if ((!e->c)) goto OffVine;
    smb_set(e, &e->a, (uint8_t)0x03);
    smb_write(e, Player_State, e->a); // otherwise set player state to climbing
    smb_inc(e, &e->y); // increment value in Y
    smb_set(e, &e->a, (uint8_t)0x08); // set block in block buffer to cover hole, then
    smb_write(e, (Block_Buffer_1 + 0xb4), e->a); // use same value to force player to climb

OffVine: // set collision detection disable flag
    smb_write(e, DisableCollisionDet, e->y);
    smb_push_ret(e, 149); goto AutoControlPlayer; Return_149: // use contents of A to move player up or right, execute sub
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position));
    smb_compare(e, e->a, 0x48); // check player's horizontal position
    if ((!e->c)) goto ExitEntr;

PlayerRdy: // set routine to be executed by game engine next frame
    smb_set(e, &e->a, (uint8_t)0x08);
    smb_write(e, GameEngineSubroutine, e->a);
    smb_set(e, &e->a, (uint8_t)0x01); // set to face player to the right
    smb_write(e, PlayerFacingDir, e->a);
    smb_shr(e, &e->a, 1); // init A
    smb_write(e, AltEntranceControl, e->a); // init mode of entry
    smb_write(e, DisableCollisionDet, e->a); // init collision detection disable flag
    smb_write(e, JoypadOverride, e->a); // nullify controller override bits

ExitEntr: // leave!
    goto Return;

//------------------------------------------------------------------------

AutoControlPlayer:
    smb_write(e, SavedJoypadBits, e->a); // override controller bits with contents of A if executing here

PlayerCtrlRoutine:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine)); // check task here
    smb_compare(e, e->a, 0x0b); // if certain value is set, branch to skip controller bit loading
    if (e->z) goto SizeChk;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType)); // are we in a water type area?
    if ((!e->z)) goto SaveJoyp;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos));
    smb_dec(e, &e->y); // if not in vertical area between
    if ((!e->z)) goto DisJoyp;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    smb_compare(e, e->a, 0xd0); // if nearing the bottom of the screen or
    if ((!e->c)) goto SaveJoyp;

DisJoyp: // disable controller bits
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, SavedJoypadBits, e->a);

SaveJoyp: // otherwise store A and B buttons in $0a
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SavedJoypadBits));
    smb_and(e, &e->a, (uint8_t)0b11000000);
    smb_write(e, A_B_Buttons, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SavedJoypadBits)); // store left and right buttons in $0c
    smb_and(e, &e->a, (uint8_t)0b00000011);
    smb_write(e, Left_Right_Buttons, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SavedJoypadBits)); // store up and down buttons in $0b
    smb_and(e, &e->a, (uint8_t)0b00001100);
    smb_write(e, Up_Down_Buttons, e->a);
    smb_and(e, &e->a, (uint8_t)0b00000100); // check for pressing down
    if (e->z) goto SizeChk;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_State)); // check player's state
    if ((!e->z)) goto SizeChk;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Left_Right_Buttons)); // check left and right
    if (e->z) goto SizeChk;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, Left_Right_Buttons, e->a); // if pressing down while on the ground,
    smb_write(e, Up_Down_Buttons, e->a); // nullify directional bits

SizeChk: // run movement subroutines
    smb_push_ret(e, 150); goto PlayerMovementSubs; Return_150:
    smb_set(e, &e->y, (uint8_t)0x01); // is player small?
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerSize));
    if ((!e->z)) goto ChkMoveDir;
    smb_set(e, &e->y, (uint8_t)0x00); // check for if crouching
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CrouchingFlag));
    if (e->z) goto ChkMoveDir;
    smb_set(e, &e->y, (uint8_t)0x02); // if big and crouching, load y with 2

ChkMoveDir: // set contents of Y as player's bounding box size control
    smb_write(e, Player_BoundBoxCtrl, e->y);
    smb_set(e, &e->a, (uint8_t)0x01); // set moving direction to right by default
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_X_Speed)); // check player's horizontal speed
    if (e->z) goto PlayerSubs;
    if ((!e->n)) goto SetMoveDir;
    smb_shl(e, &e->a, 1); // otherwise change to move to the left

SetMoveDir: // set moving direction
    smb_write(e, Player_MovingDir, e->a);

PlayerSubs: // move the screen if necessary
    smb_push_ret(e, 151); goto ScrollHandler; Return_151:
    smb_push_ret(e, 152); goto GetPlayerOffscreenBits; Return_152: // get player's offscreen bits
    smb_push_ret(e, 153); goto RelativePlayerPosition; Return_153: // get coordinates relative to the screen
    smb_set(e, &e->x, (uint8_t)0x00); // set offset for player object
    smb_push_ret(e, 154); goto BoundingBoxCore; Return_154: // get player's bounding box coordinates
    smb_push_ret(e, 155); goto PlayerBGCollision; Return_155: // do collision detection and process
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    smb_compare(e, e->a, 0x40); // check to see if player is higher than 64th pixel
    if ((!e->c)) goto PlayerHole;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->a, 0x05); // if running end-of-level routine, branch ahead
    if (e->z) goto PlayerHole;
    smb_compare(e, e->a, 0x07); // if running player entrance routine, branch ahead
    if (e->z) goto PlayerHole;
    smb_compare(e, e->a, 0x04); // if running routines $00-$03, branch ahead
    if ((!e->c)) goto PlayerHole;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_SprAttrib));
    smb_and(e, &e->a, (uint8_t)0b11011111); // otherwise nullify player's
    smb_write(e, Player_SprAttrib, e->a); // background priority flag

PlayerHole: // check player's vertical high byte
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos));
    smb_compare(e, e->a, 0x02); // for below the screen
    if (e->n) goto ExitCtrl;
    smb_set(e, &e->x, (uint8_t)0x01);
    smb_write(e, ScrollLock, e->x); // set scroll lock
    smb_set(e, &e->y, (uint8_t)0x04);
    smb_write(e, 0x07, e->y); // set value here
    smb_set(e, &e->x, (uint8_t)0x00); // use X as flag, and clear for cloud level
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)GameTimerExpiredFlag)); // check game timer expiration flag
    if ((!e->z)) goto HoleDie;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)CloudTypeOverride)); // check for cloud type override
    if ((!e->z)) goto ChkHoleX;

HoleDie: // set flag in X for player death
    smb_inc(e, &e->x);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->y, 0x0b); // check for some other routine running
    if (e->z) goto ChkHoleX;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)DeathMusicLoaded)); // check value here
    if ((!e->z)) goto HoleBottom;
    smb_inc(e, &e->y);
    smb_write(e, EventMusicQueue, e->y); // otherwise play death music
    smb_write(e, DeathMusicLoaded, e->y); // and set value here

HoleBottom:
    smb_set(e, &e->y, (uint8_t)0x06);
    smb_write(e, 0x07, e->y); // change value here

ChkHoleX: // compare vertical high byte with value set here
    smb_compare(e, e->a, smb_read(e, (uint16_t)0x07));
    if (e->n) goto ExitCtrl;
    smb_dec(e, &e->x); // otherwise decrement flag in X
    if (e->n) goto CloudExit;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)EventMusicBuffer)); // check to see if music is still playing
    if ((!e->z)) goto ExitCtrl;
    smb_set(e, &e->a, (uint8_t)0x06); // otherwise set to run lose life routine
    smb_write(e, GameEngineSubroutine, e->a); // on next frame

ExitCtrl: // leave
    goto Return;

//------------------------------------------------------------------------

CloudExit:
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, JoypadOverride, e->a); // clear controller override bits if any are set
    smb_push_ret(e, 156); goto SetEntr; Return_156: // do sub to set secondary mode
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)AltEntranceControl, &tmp); smb_inc(e, p_tmp); } // set mode of entry to 3
    goto Return;

//------------------------------------------------------------------------

Vine_AutoClimb:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos)); // check to see whether player reached position
    if ((!e->z)) goto AutoClimb;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    smb_compare(e, e->a, 0xe4);
    if ((!e->c)) goto SetEntr;

AutoClimb: // set controller bits override to up
    smb_set(e, &e->a, (uint8_t)0b00001000);
    smb_write(e, JoypadOverride, e->a);
    smb_set(e, &e->y, (uint8_t)0x03); // set player state to climbing
    smb_write(e, Player_State, e->y);
    goto AutoControlPlayer;

SetEntr: // set starting position to override
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, AltEntranceControl, e->a);
    goto ChgAreaMode; // set modes

VerticalPipeEntry:
    smb_set(e, &e->a, (uint8_t)0x01); // set 1 as movement amount
    smb_push_ret(e, 157); goto MovePlayerYAxis; Return_157: // do sub to move player downwards
    smb_push_ret(e, 158); goto ScrollHandler; Return_158: // do sub to scroll screen with saved force if necessary
    smb_set(e, &e->y, (uint8_t)0x00); // load default mode of entry
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WarpZoneControl)); // check warp zone control variable/flag
    if ((!e->z)) goto ChgAreaPipe;
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType)); // check for castle level type
    smb_compare(e, e->a, 0x03);
    if ((!e->z)) goto ChgAreaPipe;
    smb_inc(e, &e->y);
    goto ChgAreaPipe; // otherwise use mode 2

MovePlayerYAxis:
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // add contents of A to player position
    smb_write(e, Player_Y_Position, e->a);
    goto Return;

//------------------------------------------------------------------------

SideExitPipeEntry:
    smb_push_ret(e, 159); goto EnterSidePipe; Return_159: // execute sub to move player to the right
    smb_set(e, &e->y, (uint8_t)0x02);

ChgAreaPipe: // decrement timer for change of area
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)ChangeAreaTimer, &tmp); smb_dec(e, p_tmp); }
    if ((!e->z)) goto ExitCAPipe;
    smb_write(e, AltEntranceControl, e->y); // when timer expires set mode of alternate entry

ChgAreaMode: // set flag to disable screen output
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)DisableScreenFlag, &tmp); smb_inc(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, OperMode_Task, e->a); // set secondary mode of operation
    smb_write(e, Sprite0HitDetectFlag, e->a); // disable sprite 0 check

ExitCAPipe: // leave
    goto Return;

//------------------------------------------------------------------------

EnterSidePipe:
    smb_set(e, &e->a, (uint8_t)0x08); // set player's horizontal speed
    smb_write(e, Player_X_Speed, e->a);
    smb_set(e, &e->y, (uint8_t)0x01); // set controller right button by default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // mask out higher nybble of player's
    smb_and(e, &e->a, (uint8_t)0b00001111); // horizontal position
    if ((!e->z)) goto RightPipe;
    smb_write(e, Player_X_Speed, e->a); // if lower nybble = 0, set as horizontal speed
    smb_set(e, &e->y, (uint8_t)e->a); // and nullify controller bit override here

RightPipe: // use contents of Y to
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_push_ret(e, 160); goto AutoControlPlayer; Return_160: // execute player control routine with ctrl bits nulled
    goto Return;

//------------------------------------------------------------------------

PlayerChangeSize:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // check master timer control
    smb_compare(e, e->a, 0xf8); // for specific moment in time
    if ((!e->z)) goto EndChgSize;
    goto InitChangeSize; // otherwise run code to get growing/shrinking going

EndChgSize: // check again for another specific moment
    smb_compare(e, e->a, 0xc4);
    if ((!e->z)) goto ExitChgSize;
    smb_push_ret(e, 161); goto DonePlayerTask; Return_161: // otherwise do sub to init timer control and set routine

ExitChgSize: // and then leave
    goto Return;

//------------------------------------------------------------------------

PlayerInjuryBlink:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // check master timer control
    smb_compare(e, e->a, 0xf0); // for specific moment in time
    if (e->c) goto ExitBlink;
    smb_compare(e, e->a, 0xc8); // check again for another specific point
    if (e->z) goto DonePlayerTask;
    goto PlayerCtrlRoutine; // otherwise run player control routine

ExitBlink: // do unconditional branch to leave
    if ((!e->z)) goto ExitBoth;

InitChangeSize:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)PlayerChangeSizeFlag)); // if growing/shrinking flag already set
    if ((!e->z)) goto ExitBoth;
    smb_write(e, PlayerAnimCtrl, e->y); // otherwise initialize player's animation frame control
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)PlayerChangeSizeFlag, &tmp); smb_inc(e, p_tmp); } // set growing/shrinking flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerSize));
    smb_xor(e, &e->a, (uint8_t)0x01); // invert player's size
    smb_write(e, PlayerSize, e->a);

ExitBoth: // leave
    goto Return;

//------------------------------------------------------------------------

PlayerDeath:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // check master timer control
    smb_compare(e, e->a, 0xf0); // for specific moment in time
    if (e->c) goto ExitDeath;
    goto PlayerCtrlRoutine; // otherwise run player control routine

DonePlayerTask:
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, TimerControl, e->a); // initialize master timer control to continue timers
    smb_set(e, &e->a, (uint8_t)0x08);
    smb_write(e, GameEngineSubroutine, e->a); // set player control routine to run next frame
    goto Return; // leave

//------------------------------------------------------------------------

PlayerFireFlower:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // check master timer control
    smb_compare(e, e->a, 0xc0); // for specific moment in time
    if (e->z) goto ResetPalFireFlower;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1); // divide by four to change every four frames

CyclePlayerPalette:
    smb_and(e, &e->a, (uint8_t)0x03); // mask out all but d1-d0 (previously d3-d2)
    smb_write(e, 0x00, e->a); // store result here to use as palette bits
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_SprAttrib)); // get player attributes
    smb_and(e, &e->a, (uint8_t)0b11111100); // save any other bits but palette bits
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // add palette bits
    smb_write(e, Player_SprAttrib, e->a); // store as new player attributes
    goto Return; // and leave

//------------------------------------------------------------------------

ResetPalFireFlower:
    smb_push_ret(e, 162); goto DonePlayerTask; Return_162: // do sub to init timer control and run player control routine

ResetPalStar:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_SprAttrib)); // get player attributes
    smb_and(e, &e->a, (uint8_t)0b11111100); // mask out palette bits to force palette 0
    smb_write(e, Player_SprAttrib, e->a); // store as new player attributes
    goto Return; // and leave

//------------------------------------------------------------------------

ExitDeath:
    goto Return; // leave from death routine

//------------------------------------------------------------------------

FlagpoleSlide:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + 5))); // check special use enemy slot
    smb_compare(e, e->a, FlagpoleFlagObject); // for flagpole flag object
    if ((!e->z)) goto NoFPObj;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FlagpoleSoundQueue)); // load flagpole sound
    smb_write(e, Square1SoundQueue, e->a); // into square 1's sfx queue
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, FlagpoleSoundQueue, e->a); // init flagpole sound queue
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    smb_compare(e, e->y, 0x9e); // check to see if player has slid down
    if (e->c) goto SlidePlayer;
    smb_set(e, &e->a, (uint8_t)0x04); // otherwise force player to climb down (to slide)

SlidePlayer: // jump to player control routine
    goto AutoControlPlayer;

NoFPObj: // increment to next routine (this may
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)GameEngineSubroutine, &tmp); smb_inc(e, p_tmp); }
    goto Return; // be residual code)

//------------------------------------------------------------------------

PlayerEndLevel:
    smb_set(e, &e->a, (uint8_t)0x01); // force player to walk to the right
    smb_push_ret(e, 163); goto AutoControlPlayer; Return_163:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // check player's vertical position
    smb_compare(e, e->a, 0xae);
    if ((!e->c)) goto ChkStop;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScrollLock)); // if scroll lock not set, branch ahead to next part
    if (e->z) goto ChkStop;
    smb_set(e, &e->a, (uint8_t)EndOfLevelMusic);
    smb_write(e, EventMusicQueue, e->a); // load win level music in event music queue
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, ScrollLock, e->a); // turn off scroll lock to skip this part later

ChkStop: // get player collision bits
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_CollisionBits));
    smb_shr(e, &e->a, 1); // check for d0 set
    if (e->c) goto RdyNextA;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)StarFlagTaskControl)); // if star flag task control already set,
    if ((!e->z)) goto InCastle;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)StarFlagTaskControl, &tmp); smb_inc(e, p_tmp); } // otherwise set task control now (this gets ball rolling!)

InCastle: // set player's background priority bit to
    smb_set(e, &e->a, (uint8_t)0b00100000);
    smb_write(e, Player_SprAttrib, e->a); // give illusion of being inside the castle

RdyNextA:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)StarFlagTaskControl));
    smb_compare(e, e->a, 0x05); // if star flag task control not yet set
    if ((!e->z)) goto ExitNA;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)LevelNumber, &tmp); smb_inc(e, p_tmp); } // increment level number used for game logic
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)LevelNumber));
    smb_compare(e, e->a, 0x03); // check to see if we have yet reached level -4
    if ((!e->z)) goto NextArea;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // get world number as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CoinTallyFor1Ups)); // check third area coin tally for bonus 1-ups
    smb_compare(e, e->a, smb_read(e, (uint16_t)(Hidden1UpCoinAmts + e->y))); // against minimum value, if player has not collected
    if ((!e->c)) goto NextArea;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Hidden1UpFlag, &tmp); smb_inc(e, p_tmp); } // otherwise set hidden 1-up box control flag

NextArea: // increment area number used for address loader
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)AreaNumber, &tmp); smb_inc(e, p_tmp); }
    smb_push_ret(e, 164); goto LoadAreaPointer; Return_164: // get new level pointer
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)FetchNewGameTimerFlag, &tmp); smb_inc(e, p_tmp); } // set flag to load new game timer
    smb_push_ret(e, 165); goto ChgAreaMode; Return_165: // do sub to set secondary mode, disable screen and sprite 0
    smb_write(e, HalfwayPage, e->a); // reset halfway page to 0 (beginning)
    smb_set(e, &e->a, (uint8_t)Silence);
    smb_write(e, EventMusicQueue, e->a); // silence music and leave

ExitNA:
    goto Return;

//------------------------------------------------------------------------

PlayerMovementSubs:
    smb_set(e, &e->a, (uint8_t)0x00); // set A to init crouch flag by default
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)PlayerSize)); // is player small?
    if ((!e->z)) goto SetCrouch;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_State)); // check state of player
    if ((!e->z)) goto ProcMove;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Up_Down_Buttons)); // load controller bits for up and down
    smb_and(e, &e->a, (uint8_t)0b00000100); // single out bit for down button

SetCrouch: // store value in crouch flag
    smb_write(e, CrouchingFlag, e->a);

ProcMove: // run sub related to jumping and swimming
    smb_push_ret(e, 166); goto PlayerPhysicsSub; Return_166:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerChangeSizeFlag)); // if growing/shrinking flag set,
    if ((!e->z)) goto NoMoveSub;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_State));
    smb_compare(e, e->a, 0x03); // get player state
    if (e->z) goto MoveSubs;
    smb_set(e, &e->y, (uint8_t)0x18);
    smb_write(e, ClimbSideTimer, e->y); // otherwise reset timer now

MoveSubs:
    switch (e->a)
    {
    case 0:
        goto OnGroundStateSub;
    case 1:
        goto JumpSwimSub;
    case 2:
        goto FallingSub;
    case 3:
        goto ClimbingSub;
    }

NoMoveSub:
    goto Return;

//------------------------------------------------------------------------

OnGroundStateSub:
    smb_push_ret(e, 167); goto GetPlayerAnimSpeed; Return_167: // do a sub to set animation frame timing
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Left_Right_Buttons));
    if (e->z) goto GndMove;
    smb_write(e, PlayerFacingDir, e->a); // otherwise set new facing direction

GndMove: // do a sub to impose friction on player's walk/run
    smb_push_ret(e, 168); goto ImposeFriction; Return_168:
    smb_push_ret(e, 169); goto MovePlayerHorizontally; Return_169: // do another sub to move player horizontally
    smb_write(e, Player_X_Scroll, e->a); // set returned value as player's movement speed for scroll
    goto Return;

//------------------------------------------------------------------------

FallingSub:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VerticalForceDown));
    smb_write(e, VerticalForce, e->a); // dump vertical movement force for falling into main one
    goto LRAir; // movement force, then skip ahead to process left/right movement

JumpSwimSub:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_Y_Speed)); // if player's vertical speed zero
    if ((!e->n)) goto DumpFall;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)A_B_Buttons));
    smb_and(e, &e->a, (uint8_t)A_Button); // check to see if A button is being pressed
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PreviousA_B_Buttons)); // and was pressed in previous frame
    if ((!e->z)) goto ProcSwim;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)JumpOrigin_Y_Position)); // get vertical position player jumped from
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // subtract current from original vertical coordinate
    smb_compare(e, e->a, smb_read(e, (uint16_t)DiffToHaltJump)); // compare to value set here to see if player is in mid-jump
    if ((!e->c)) goto ProcSwim;

DumpFall: // otherwise dump falling into main fractional
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VerticalForceDown));
    smb_write(e, VerticalForce, e->a);

ProcSwim: // if swimming flag not set,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SwimmingFlag));
    if (e->z) goto LRAir;
    smb_push_ret(e, 170); goto GetPlayerAnimSpeed; Return_170: // do a sub to get animation frame timing
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    smb_compare(e, e->a, 0x14); // check vertical position against preset value
    if (e->c) goto LRWater;
    smb_set(e, &e->a, (uint8_t)0x18);
    smb_write(e, VerticalForce, e->a); // otherwise set fractional

LRWater: // check left/right controller bits (check for swimming)
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Left_Right_Buttons));
    if (e->z) goto LRAir;
    smb_write(e, PlayerFacingDir, e->a); // otherwise set facing direction accordingly

LRAir: // check left/right controller bits (check for jumping/falling)
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Left_Right_Buttons));
    if (e->z) goto JSMove;
    smb_push_ret(e, 171); goto ImposeFriction; Return_171: // otherwise process horizontal movement

JSMove: // do a sub to move player horizontally
    smb_push_ret(e, 172); goto MovePlayerHorizontally; Return_172:
    smb_write(e, Player_X_Scroll, e->a); // set player's speed here, to be used for scroll later
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->a, 0x0b); // check for specific routine selected
    if ((!e->z)) goto ExitMov1;
    smb_set(e, &e->a, (uint8_t)0x28);
    smb_write(e, VerticalForce, e->a); // otherwise set fractional

ExitMov1: // jump to move player vertically, then leave
    goto MovePlayerVertically;

ClimbingSub:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_YMF_Dummy));
    e->c = (uint8_t)0; // add movement force to dummy variable
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_MoveForce)); // save with carry
    smb_write(e, Player_YMF_Dummy, e->a);
    smb_set(e, &e->y, (uint8_t)0x00); // set default adder here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Speed)); // get player's vertical speed
    if ((!e->n)) goto MoveOnVine;
    smb_dec(e, &e->y); // otherwise set adder to $ff

MoveOnVine: // store adder here
    smb_write(e, 0x00, e->y);
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // add carry to player's vertical position
    smb_write(e, Player_Y_Position, e->a); // and store to move player up or down
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos));
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // add carry to player's page location
    smb_write(e, Player_Y_HighPos, e->a); // and store
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Left_Right_Buttons)); // compare left/right controller bits
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_CollisionBits)); // to collision flag
    if (e->z) goto InitCSTimer;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)ClimbSideTimer)); // otherwise check timer
    if ((!e->z)) goto ExitCSub;
    smb_set(e, &e->y, (uint8_t)0x18);
    smb_write(e, ClimbSideTimer, e->y); // otherwise set timer now
    smb_set(e, &e->x, (uint8_t)0x00); // set default offset here
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)PlayerFacingDir)); // get facing direction
    smb_shr(e, &e->a, 1); // move right button controller bit to carry
    if (e->c) goto ClimbFD;
    smb_inc(e, &e->x);
    smb_inc(e, &e->x); // otherwise increment offset by 2 bytes

ClimbFD: // check to see if facing right
    smb_dec(e, &e->y);
    if (e->z) goto CSetFDir;
    smb_inc(e, &e->x); // otherwise increment by 1 byte

CSetFDir:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position));
    e->c = (uint8_t)0; // add or subtract from player's horizontal position
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ClimbAdderLow + e->x))); // using value here as adder and X as offset
    smb_write(e, Player_X_Position, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc)); // add or subtract carry or borrow using value here
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ClimbAdderHigh + e->x))); // from the player's page location
    smb_write(e, Player_PageLoc, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Left_Right_Buttons)); // get left/right controller bits again
    smb_xor(e, &e->a, (uint8_t)0b00000011); // invert them and store them while player
    smb_write(e, PlayerFacingDir, e->a); // is on vine to face player in opposite direction

ExitCSub: // then leave
    goto Return;

//------------------------------------------------------------------------

InitCSTimer: // initialize timer here
    smb_write(e, ClimbSideTimer, e->a);
    goto Return;

//------------------------------------------------------------------------

PlayerPhysicsSub:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_State)); // check player state
    smb_compare(e, e->a, 0x03);
    if ((!e->z)) goto CheckForJumping;
    smb_set(e, &e->y, (uint8_t)0x00);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Up_Down_Buttons)); // get controller bits for up/down
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_CollisionBits)); // check against player's collision detection bits
    if (e->z) goto ProcClimb;
    smb_inc(e, &e->y);
    smb_and(e, &e->a, (uint8_t)0b00001000); // check for pressing up
    if ((!e->z)) goto ProcClimb;
    smb_inc(e, &e->y);

ProcClimb: // load value here
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(Climb_Y_MForceData + e->y)));
    smb_write(e, Player_Y_MoveForce, e->x); // store as vertical movement force
    smb_set(e, &e->a, (uint8_t)0x08); // load default animation timing
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(Climb_Y_SpeedData + e->y))); // load some other value here
    smb_write(e, Player_Y_Speed, e->x); // store as vertical speed
    if (e->n) goto SetCAnim;
    smb_shr(e, &e->a, 1); // otherwise divide timer setting by 2

SetCAnim: // store animation timer setting and leave
    smb_write(e, PlayerAnimTimerSet, e->a);
    goto Return;

//------------------------------------------------------------------------

CheckForJumping:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)JumpspringAnimCtrl)); // if jumpspring animating,
    if ((!e->z)) goto NoJump;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)A_B_Buttons)); // check for A button press
    smb_and(e, &e->a, (uint8_t)A_Button);
    if (e->z) goto NoJump;
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PreviousA_B_Buttons)); // if button not pressed in previous frame, branch
    if (e->z) goto ProcJumping;

NoJump: // otherwise, jump to something else
    goto X_Physics;

ProcJumping:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_State)); // check player state
    if (e->z) goto InitJS;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SwimmingFlag)); // if swimming flag not set, jump to do something else
    if (e->z) goto NoJump;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)JumpSwimTimer)); // if jump/swim timer nonzero, branch
    if ((!e->z)) goto InitJS;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Speed)); // check player's vertical speed
    if ((!e->n)) goto InitJS;
    goto X_Physics; // if timer at zero and player still rising, do not swim

InitJS: // set jump/swim timer
    smb_set(e, &e->a, (uint8_t)0x20);
    smb_write(e, JumpSwimTimer, e->a);
    smb_set(e, &e->y, (uint8_t)0x00); // initialize vertical force and dummy variable
    smb_write(e, Player_YMF_Dummy, e->y);
    smb_write(e, Player_Y_MoveForce, e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos)); // get vertical high and low bytes of jump origin
    smb_write(e, JumpOrigin_Y_HighPos, e->a); // and store them next to each other here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    smb_write(e, JumpOrigin_Y_Position, e->a);
    smb_set(e, &e->a, (uint8_t)0x01); // set player state to jumping/swimming
    smb_write(e, Player_State, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_XSpeedAbsolute)); // check value related to walking/running speed
    smb_compare(e, e->a, 0x09);
    if ((!e->c)) goto ChkWtr;
    smb_inc(e, &e->y); // for each amount equal or exceeded
    smb_compare(e, e->a, 0x10);
    if ((!e->c)) goto ChkWtr;
    smb_inc(e, &e->y);
    smb_compare(e, e->a, 0x19);
    if ((!e->c)) goto ChkWtr;
    smb_inc(e, &e->y);
    smb_compare(e, e->a, 0x1c);
    if ((!e->c)) goto ChkWtr;
    smb_inc(e, &e->y);

ChkWtr: // set value here (apparently always set to 1)
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, DiffToHaltJump, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SwimmingFlag)); // if swimming flag disabled, branch
    if (e->z) goto GetYPhy;
    smb_set(e, &e->y, (uint8_t)0x05); // otherwise set Y to 5, range is 5-6
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Whirlpool_Flag)); // if whirlpool flag not set, branch
    if (e->z) goto GetYPhy;
    smb_inc(e, &e->y); // otherwise increment to 6

GetYPhy: // store appropriate jump/swim
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(JumpMForceData + e->y)));
    smb_write(e, VerticalForce, e->a); // data here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FallMForceData + e->y)));
    smb_write(e, VerticalForceDown, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(InitMForceData + e->y)));
    smb_write(e, Player_Y_MoveForce, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerYSpdData + e->y)));
    smb_write(e, Player_Y_Speed, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SwimmingFlag)); // if swimming flag disabled, branch
    if (e->z) goto PJumpSnd;
    smb_set(e, &e->a, (uint8_t)Sfx_EnemyStomp); // load swim/goomba stomp sound into
    smb_write(e, Square1SoundQueue, e->a); // square 1's sfx queue
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    smb_compare(e, e->a, 0x14); // check vertical low byte of player position
    if (e->c) goto X_Physics;
    smb_set(e, &e->a, (uint8_t)0x00); // otherwise reset player's vertical speed
    smb_write(e, Player_Y_Speed, e->a); // and jump to something else to keep player
    goto X_Physics; // from swimming above water level

PJumpSnd: // load big mario's jump sound by default
    smb_set(e, &e->a, (uint8_t)Sfx_BigJump);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)PlayerSize)); // is mario big?
    if (e->z) goto SJumpSnd;
    smb_set(e, &e->a, (uint8_t)Sfx_SmallJump); // if not, load small mario's jump sound

SJumpSnd: // store appropriate jump sound in square 1 sfx queue
    smb_write(e, Square1SoundQueue, e->a);

X_Physics:
    smb_set(e, &e->y, (uint8_t)0x00);
    smb_write(e, 0x00, e->y); // init value here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_State)); // if mario is on the ground, branch
    if (e->z) goto ProcPRun;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_XSpeedAbsolute)); // check something that seems to be related
    smb_compare(e, e->a, 0x19); // to mario's speed
    if (e->c) goto GetXPhy;
    if ((!e->c)) goto ChkRFast;

ProcPRun: // if mario on the ground, increment Y
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType)); // check area type
    if (e->z) goto ChkRFast;
    smb_dec(e, &e->y); // decrement Y by default for non-water type area
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Left_Right_Buttons)); // get left/right controller bits
    smb_compare(e, e->a, smb_read(e, (uint16_t)Player_MovingDir)); // check against moving direction
    if ((!e->z)) goto ChkRFast;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)A_B_Buttons)); // check for b button pressed
    smb_and(e, &e->a, (uint8_t)B_Button);
    if ((!e->z)) goto SetRTmr;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)RunningTimer)); // check for running timer set
    if ((!e->z)) goto GetXPhy;

ChkRFast: // if running timer not set or level type is water,
    smb_inc(e, &e->y);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_inc(e, p_tmp); } // increment Y again and temp variable in memory
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)RunningSpeed));
    if ((!e->z)) goto FastXSp;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_XSpeedAbsolute));
    smb_compare(e, e->a, 0x21); // otherwise check player's walking/running speed
    if ((!e->c)) goto GetXPhy;

FastXSp: // if running speed set or speed => $21 increment $00
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_inc(e, p_tmp); }
    goto GetXPhy; // and jump ahead

SetRTmr: // if b button pressed, set running timer
    smb_set(e, &e->a, (uint8_t)0x0a);
    smb_write(e, RunningTimer, e->a);

GetXPhy: // get maximum speed to the left
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MaxLeftXSpdData + e->y)));
    smb_write(e, MaximumLeftSpeed, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine)); // check for specific routine running
    smb_compare(e, e->a, 0x07); // (player entrance)
    if ((!e->z)) goto GetXPhy2;
    smb_set(e, &e->y, (uint8_t)0x03); // otherwise set Y to 3

GetXPhy2: // get maximum speed to the right
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MaxRightXSpdData + e->y)));
    smb_write(e, MaximumRightSpeed, e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x00)); // get other value in memory
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FrictionData + e->y))); // get value using value in memory as offset
    smb_write(e, FrictionAdderLow, e->a);
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, FrictionAdderHigh, e->a); // init something here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerFacingDir));
    smb_compare(e, e->a, smb_read(e, (uint16_t)Player_MovingDir)); // check facing direction against moving direction
    if (e->z) goto ExitPhy;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)FrictionAdderLow, &tmp); smb_shl(e, p_tmp, 1); } // otherwise shift d7 of friction adder low into carry
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)FrictionAdderHigh, &tmp); smb_rol(e, p_tmp); } // then rotate carry onto d0 of friction adder high

ExitPhy: // and then leave
    goto Return;

//------------------------------------------------------------------------

GetPlayerAnimSpeed:
    smb_set(e, &e->y, (uint8_t)0x00); // initialize offset in Y
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_XSpeedAbsolute)); // check player's walking/running speed
    smb_compare(e, e->a, 0x1c); // against preset amount
    if (e->c) goto SetRunSpd;
    smb_inc(e, &e->y); // otherwise increment Y
    smb_compare(e, e->a, 0x0e); // compare against lower amount
    if (e->c) goto ChkSkid;
    smb_inc(e, &e->y); // otherwise increment Y again

ChkSkid: // get controller bits
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SavedJoypadBits));
    smb_and(e, &e->a, (uint8_t)0b01111111); // mask out A button
    if (e->z) goto SetAnimSpd;
    smb_and(e, &e->a, (uint8_t)0x03); // mask out all others except left and right
    smb_compare(e, e->a, smb_read(e, (uint16_t)Player_MovingDir)); // check against moving direction
    if ((!e->z)) goto ProcSkid;
    smb_set(e, &e->a, (uint8_t)0x00); // otherwise set zero value here

SetRunSpd: // store zero or running speed here
    smb_write(e, RunningSpeed, e->a);
    goto SetAnimSpd;

ProcSkid: // check player's walking/running speed
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_XSpeedAbsolute));
    smb_compare(e, e->a, 0x0b); // against one last amount
    if (e->c) goto SetAnimSpd;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerFacingDir));
    smb_write(e, Player_MovingDir, e->a); // otherwise use facing direction to set moving direction
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, Player_X_Speed, e->a); // nullify player's horizontal speed
    smb_write(e, Player_X_MoveForce, e->a); // and dummy variable for player

SetAnimSpd: // get animation timer setting using Y as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerAnimTmrData + e->y)));
    smb_write(e, PlayerAnimTimerSet, e->a);
    goto Return;

//------------------------------------------------------------------------

ImposeFriction:
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_CollisionBits)); // perform AND between left/right controller bits and collision flag
    smb_compare(e, e->a, 0x00); // then compare to zero (this instruction is redundant)
    if ((!e->z)) goto JoypFrict;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Speed));
    if (e->z) goto SetAbsSpd;
    if ((!e->n)) goto RghtFrict;
    if (e->n) goto LeftFrict;

JoypFrict: // put right controller bit into carry
    smb_shr(e, &e->a, 1);
    if ((!e->c)) goto RghtFrict;

LeftFrict: // load value set here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_MoveForce));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrictionAdderLow)); // add to it another value set here
    smb_write(e, Player_X_MoveForce, e->a); // store here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Speed));
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrictionAdderHigh)); // add value plus carry to horizontal speed
    smb_write(e, Player_X_Speed, e->a); // set as new horizontal speed
    smb_compare(e, e->a, smb_read(e, (uint16_t)MaximumRightSpeed)); // compare against maximum value for right movement
    if (e->n) goto XSpdSign;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)MaximumRightSpeed)); // otherwise set preset value as horizontal speed
    smb_write(e, Player_X_Speed, e->a); // thus slowing the player's left movement down
    goto SetAbsSpd; // skip to the end

RghtFrict: // load value set here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_MoveForce));
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrictionAdderLow)); // subtract from it another value set here
    smb_write(e, Player_X_MoveForce, e->a); // store here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Speed));
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrictionAdderHigh)); // subtract value plus borrow from horizontal speed
    smb_write(e, Player_X_Speed, e->a); // set as new horizontal speed
    smb_compare(e, e->a, smb_read(e, (uint16_t)MaximumLeftSpeed)); // compare against maximum value for left movement
    if ((!e->n)) goto XSpdSign;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)MaximumLeftSpeed)); // otherwise set preset value as horizontal speed
    smb_write(e, Player_X_Speed, e->a); // thus slowing the player's right movement down

XSpdSign: // if player not moving or moving to the right,
    smb_compare(e, e->a, 0x00);
    if ((!e->n)) goto SetAbsSpd;
    smb_xor(e, &e->a, (uint8_t)0xff);
    e->c = (uint8_t)0; // otherwise get two's compliment to get absolute
    smb_add(e, &e->a, (uint8_t)0x01); // unsigned walking/running speed

SetAbsSpd: // store walking/running speed here and leave
    smb_write(e, Player_XSpeedAbsolute, e->a);
    goto Return;

//------------------------------------------------------------------------

ProcFireball_Bubble:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerStatus)); // check player's status
    smb_compare(e, e->a, 0x02);
    if ((!e->c)) goto ProcAirBubbles;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)A_B_Buttons));
    smb_and(e, &e->a, (uint8_t)B_Button); // check for b button pressed
    if (e->z) goto ProcFireballs;
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PreviousA_B_Buttons));
    if ((!e->z)) goto ProcFireballs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FireballCounter)); // load fireball counter
    smb_and(e, &e->a, (uint8_t)0b00000001); // get LSB and use as offset for buffer
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Fireball_State + e->x))); // load fireball state
    if ((!e->z)) goto ProcFireballs;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos)); // if player too high or too low, branch
    smb_dec(e, &e->y);
    if ((!e->z)) goto ProcFireballs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CrouchingFlag)); // if player crouching, branch
    if ((!e->z)) goto ProcFireballs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_State)); // if player's state = climbing, branch
    smb_compare(e, e->a, 0x03);
    if (e->z) goto ProcFireballs;
    smb_set(e, &e->a, (uint8_t)Sfx_Fireball); // play fireball sound effect
    smb_write(e, Square1SoundQueue, e->a);
    smb_set(e, &e->a, (uint8_t)0x02); // load state
    smb_write(e, (Fireball_State + e->x), e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)PlayerAnimTimerSet)); // copy animation frame timer setting
    smb_write(e, FireballThrowingTimer, e->y); // into fireball throwing timer
    smb_dec(e, &e->y);
    smb_write(e, PlayerAnimTimer, e->y); // decrement and store in player's animation timer
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)FireballCounter, &tmp); smb_inc(e, p_tmp); } // increment fireball counter

ProcFireballs:
    smb_set(e, &e->x, (uint8_t)0x00);
    smb_push_ret(e, 173); goto FireballObjCore; Return_173: // process first fireball object
    smb_set(e, &e->x, (uint8_t)0x01);
    smb_push_ret(e, 174); goto FireballObjCore; Return_174: // process second fireball object, then do air bubbles

ProcAirBubbles:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType)); // if not water type level, skip the rest of this
    if ((!e->z)) goto BublExit;
    smb_set(e, &e->x, (uint8_t)0x02); // otherwise load counter and use as offset

BublLoop: // store offset
    smb_write(e, ObjectOffset, e->x);
    smb_push_ret(e, 175); goto BubbleCheck; Return_175: // check timers and coordinates, create air bubble
    smb_push_ret(e, 176); goto RelativeBubblePosition; Return_176: // get relative coordinates
    smb_push_ret(e, 177); goto GetBubbleOffscreenBits; Return_177: // get offscreen information
    smb_push_ret(e, 178); goto DrawBubble; Return_178: // draw the air bubble
    smb_dec(e, &e->x);
    if ((!e->n)) goto BublLoop;

BublExit: // then leave
    goto Return;

//------------------------------------------------------------------------

FireballObjCore:
    smb_write(e, ObjectOffset, e->x); // store offset as current object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Fireball_State + e->x))); // check for d7 = 1
    smb_shl(e, &e->a, 1);
    if (e->c) goto FireballExplosion;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Fireball_State + e->x))); // if fireball inactive, branch to leave
    if (e->z) goto NoFBall;
    smb_dec(e, &e->y); // if fireball state set to 1, skip this part and just run it
    if (e->z) goto RunFB;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // get player's horizontal position
    smb_add(e, &e->a, (uint8_t)0x04); // add four pixels and store as fireball's horizontal position
    smb_write(e, (Fireball_X_Position + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc)); // get player's page location
    smb_add(e, &e->a, (uint8_t)0x00); // add carry and store as fireball's page location
    smb_write(e, (Fireball_PageLoc + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // get player's vertical position and store
    smb_write(e, (Fireball_Y_Position + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x01); // set high byte of vertical position
    smb_write(e, (Fireball_Y_HighPos + e->x), e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)PlayerFacingDir)); // get player's facing direction
    smb_dec(e, &e->y); // decrement to use as offset here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FireballXSpdData + e->y))); // set horizontal speed of fireball accordingly
    smb_write(e, (Fireball_X_Speed + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x04); // set vertical speed of fireball
    smb_write(e, (Fireball_Y_Speed + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x07);
    smb_write(e, (Fireball_BoundBoxCtrl + e->x), e->a); // set bounding box size control for fireball
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Fireball_State + e->x), &tmp); smb_dec(e, p_tmp); } // decrement state to 1 to skip this part from now on

RunFB: // add 7 to offset to use
    smb_set(e, &e->a, (uint8_t)e->x);
    e->c = (uint8_t)0; // as fireball offset for next routines
    smb_add(e, &e->a, (uint8_t)0x07);
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)0x50); // set downward movement force here
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)0x03); // set maximum speed here
    smb_write(e, 0x02, e->a);
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_push_ret(e, 179); goto ImposeGravity; Return_179: // do sub here to impose gravity on fireball and move vertically
    smb_push_ret(e, 180); goto MoveObjectHorizontally; Return_180: // do another sub to move it horizontally
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // return fireball offset to X
    smb_push_ret(e, 181); goto RelativeFireballPosition; Return_181: // get relative coordinates
    smb_push_ret(e, 182); goto GetFireballOffscreenBits; Return_182: // get offscreen information
    smb_push_ret(e, 183); goto GetFireballBoundBox; Return_183: // get bounding box coordinates
    smb_push_ret(e, 184); goto FireballBGCollision; Return_184: // do fireball to background collision detection
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FBall_OffscreenBits)); // get fireball offscreen bits
    smb_and(e, &e->a, (uint8_t)0b11001100); // mask out certain bits
    if ((!e->z)) goto EraseFB;
    smb_push_ret(e, 185); goto FireballEnemyCollision; Return_185: // do fireball to enemy collision detection and deal with collisions
    goto DrawFireball; // draw fireball appropriately and leave

EraseFB: // erase fireball state
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (Fireball_State + e->x), e->a);

NoFBall: // leave
    goto Return;

//------------------------------------------------------------------------

FireballExplosion:
    smb_push_ret(e, 186); goto RelativeFireballPosition; Return_186:
    goto DrawExplosion_Fireball;

BubbleCheck:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PseudoRandomBitReg + 1) + e->x))); // get part of LSFR
    smb_and(e, &e->a, (uint8_t)0x01);
    smb_write(e, 0x07, e->a); // store pseudorandom bit here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Bubble_Y_Position + e->x))); // get vertical coordinate for air bubble
    smb_compare(e, e->a, 0xf8); // if offscreen coordinate not set,
    if ((!e->z)) goto MoveBubl;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AirBubbleTimer)); // if air bubble timer not expired,
    if ((!e->z)) goto ExitBubl;

SetupBubble:
    smb_set(e, &e->y, (uint8_t)0x00); // load default value here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerFacingDir)); // get player's facing direction
    smb_shr(e, &e->a, 1); // move d0 to carry
    if ((!e->c)) goto PosBubl;
    smb_set(e, &e->y, (uint8_t)0x08); // otherwise load alternate value here

PosBubl: // use value loaded as adder
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // add to player's horizontal position
    smb_write(e, (Bubble_X_Position + e->x), e->a); // save as horizontal position for airbubble
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc));
    smb_add(e, &e->a, (uint8_t)0x00); // add carry to player's page location
    smb_write(e, (Bubble_PageLoc + e->x), e->a); // save as page location for airbubble
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    e->c = (uint8_t)0; // add eight pixels to player's vertical position
    smb_add(e, &e->a, (uint8_t)0x08);
    smb_write(e, (Bubble_Y_Position + e->x), e->a); // save as vertical position for air bubble
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Bubble_Y_HighPos + e->x), e->a); // set vertical high byte for air bubble
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x07)); // get pseudorandom bit, use as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BubbleTimerData + e->y))); // get data for air bubble timer
    smb_write(e, AirBubbleTimer, e->a); // set air bubble timer

MoveBubl: // get pseudorandom bit again, use as offset
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x07));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Bubble_YMF_Dummy + e->x)));
    e->c = (uint8_t)1; // subtract pseudorandom amount from dummy variable
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Bubble_MForceData + e->y)));
    smb_write(e, (Bubble_YMF_Dummy + e->x), e->a); // save dummy variable
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Bubble_Y_Position + e->x)));
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow from airbubble's vertical coordinate
    smb_compare(e, e->a, 0x20); // if below the status bar,
    if (e->c) goto Y_Bubl;
    smb_set(e, &e->a, (uint8_t)0xf8); // otherwise set offscreen coordinate

Y_Bubl: // store as new vertical coordinate for air bubble
    smb_write(e, (Bubble_Y_Position + e->x), e->a);

ExitBubl: // leave
    goto Return;

//------------------------------------------------------------------------

RunGameTimer:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode)); // get primary mode of operation
    if (e->z) goto ExGTimer;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->a, 0x08); // if routine number less than eight running,
    if ((!e->c)) goto ExGTimer;
    smb_compare(e, e->a, 0x0b); // if running death routine,
    if (e->z) goto ExGTimer;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos));
    smb_compare(e, e->a, 0x02); // if player below the screen,
    if (e->c) goto ExGTimer;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameTimerCtrlTimer)); // if game timer control not yet expired,
    if ((!e->z)) goto ExGTimer;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameTimerDisplay));
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(GameTimerDisplay + 1))); // otherwise check game timer digits
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(GameTimerDisplay + 2)));
    if (e->z) goto TimeUpOn;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)GameTimerDisplay)); // otherwise check first digit
    smb_dec(e, &e->y); // if first digit not on 1,
    if ((!e->z)) goto ResGTCtrl;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(GameTimerDisplay + 1))); // otherwise check second and third digits
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(GameTimerDisplay + 2)));
    if ((!e->z)) goto ResGTCtrl;
    smb_set(e, &e->a, (uint8_t)TimeRunningOutMusic);
    smb_write(e, EventMusicQueue, e->a); // otherwise load time running out music

ResGTCtrl: // reset game timer control
    smb_set(e, &e->a, (uint8_t)0x18);
    smb_write(e, GameTimerCtrlTimer, e->a);
    smb_set(e, &e->y, (uint8_t)0x23); // set offset for last digit
    smb_set(e, &e->a, (uint8_t)0xff); // set value to decrement game timer digit
    smb_write(e, (DigitModifier + 5), e->a);
    smb_push_ret(e, 187); goto DigitsMathRoutine; Return_187: // do sub to decrement game timer slowly
    smb_set(e, &e->a, (uint8_t)0xa4); // set status nybbles to update game timer display
    goto PrintStatusBarNumbers; // do sub to update the display

TimeUpOn: // init player status (note A will always be zero here)
    smb_write(e, PlayerStatus, e->a);
    smb_push_ret(e, 188); goto ForceInjury; Return_188: // do sub to kill the player (note player is small here)
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)GameTimerExpiredFlag, &tmp); smb_inc(e, p_tmp); } // set game timer expiration flag

ExGTimer: // leave
    goto Return;

//------------------------------------------------------------------------

WarpZoneObject:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScrollLock)); // check for scroll lock flag
    if (e->z) goto ExGTimer;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // check to see if player's vertical coordinate has
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos)); // same bits set as in vertical high byte (why?)
    if ((!e->z)) goto ExGTimer;
    smb_write(e, ScrollLock, e->a); // otherwise nullify scroll lock flag
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)WarpZoneControl, &tmp); smb_inc(e, p_tmp); } // increment warp zone flag to make warp pipes for warp zone
    goto EraseEnemyObject; // kill this object

ProcessWhirlpools:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType)); // check for water type level
    if ((!e->z)) goto ExitWh;
    smb_write(e, Whirlpool_Flag, e->a); // otherwise initialize whirlpool flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if master timer control set,
    if ((!e->z)) goto ExitWh;
    smb_set(e, &e->y, (uint8_t)0x04); // otherwise start with last whirlpool data

WhLoop: // get left extent of whirlpool
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Whirlpool_LeftExtent + e->y)));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Whirlpool_Length + e->y))); // add length of whirlpool
    smb_write(e, 0x02, e->a); // store result as right extent here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Whirlpool_PageLoc + e->y))); // get page location
    if (e->z) goto NextWh;
    smb_add(e, &e->a, (uint8_t)0x00); // add carry
    smb_write(e, 0x01, e->a); // store result as page location of right extent here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // get player's horizontal position
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Whirlpool_LeftExtent + e->y))); // subtract left extent
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc)); // get player's page location
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Whirlpool_PageLoc + e->y))); // subtract borrow
    if (e->n) goto NextWh;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // otherwise get right extent
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // subtract player's horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // get right extent's page location
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc)); // subtract borrow
    if ((!e->n)) goto WhirlpoolActivate;

NextWh: // move onto next whirlpool data
    smb_dec(e, &e->y);
    if ((!e->n)) goto WhLoop;

ExitWh: // leave
    goto Return;

//------------------------------------------------------------------------

WhirlpoolActivate:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Whirlpool_Length + e->y))); // get length of whirlpool
    smb_shr(e, &e->a, 1); // divide by 2
    smb_write(e, 0x00, e->a); // save here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Whirlpool_LeftExtent + e->y))); // get left extent of whirlpool
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // add length divided by 2
    smb_write(e, 0x01, e->a); // save as center of whirlpool
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Whirlpool_PageLoc + e->y))); // get page location
    smb_add(e, &e->a, (uint8_t)0x00); // add carry
    smb_write(e, 0x00, e->a); // save as page location of whirlpool center
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_shr(e, &e->a, 1); // shift d0 into carry (to run on every other frame)
    if ((!e->c)) goto WhPull;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // get center
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // subtract player's horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // get page location of center
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc)); // subtract borrow
    if ((!e->n)) goto LeftWh;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // otherwise slowly pull player left, towards the center
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x01); // subtract one pixel
    smb_write(e, Player_X_Position, e->a); // set player's new horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc));
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow
    goto SetPWh; // jump to set player's new page location

LeftWh: // get player's collision bits
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_CollisionBits));
    smb_shr(e, &e->a, 1); // shift d0 into carry
    if ((!e->c)) goto WhPull;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // otherwise slowly pull player right, towards the center
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x01); // add one pixel
    smb_write(e, Player_X_Position, e->a); // set player's new horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc));
    smb_add(e, &e->a, (uint8_t)0x00); // add carry

SetPWh: // set player's new page location
    smb_write(e, Player_PageLoc, e->a);

WhPull:
    smb_set(e, &e->a, (uint8_t)0x10);
    smb_write(e, 0x00, e->a); // set vertical movement force
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, Whirlpool_Flag, e->a); // set whirlpool flag to be used later
    smb_write(e, 0x02, e->a); // also set maximum vertical speed
    smb_shr(e, &e->a, 1);
    smb_set(e, &e->x, (uint8_t)e->a); // set X for player offset
    goto ImposeGravity; // jump to put whirlpool effect on player vertically, do not return

FlagpoleRoutine:
    smb_set(e, &e->x, (uint8_t)0x05); // set enemy object offset
    smb_write(e, ObjectOffset, e->x); // to special use slot
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, FlagpoleFlagObject); // if flagpole flag not found,
    if ((!e->z)) goto ExitFlagP;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->a, 0x04); // if flagpole slide routine not running,
    if ((!e->z)) goto SkipScore;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_State));
    smb_compare(e, e->a, 0x03); // if player state not climbing,
    if ((!e->z)) goto SkipScore;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // check flagpole flag's vertical coordinate
    smb_compare(e, e->a, 0xaa); // if flagpole flag down to a certain point,
    if (e->c) goto GiveFPScr;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // check player's vertical coordinate
    smb_compare(e, e->a, 0xa2); // if player down to a certain point,
    if (e->c) goto GiveFPScr;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_YMF_Dummy + e->x)));
    smb_add(e, &e->a, (uint8_t)0xff); // add movement amount to dummy variable
    smb_write(e, (Enemy_YMF_Dummy + e->x), e->a); // save dummy variable
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get flag's vertical coordinate
    smb_add(e, &e->a, (uint8_t)0x01); // add 1 plus carry to move flag, and
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // store vertical coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FlagpoleFNum_YMFDummy));
    e->c = (uint8_t)1; // subtract movement amount from dummy variable
    smb_sub(e, &e->a, (uint8_t)0xff);
    smb_write(e, FlagpoleFNum_YMFDummy, e->a); // save dummy variable
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FlagpoleFNum_Y_Pos));
    smb_sub(e, &e->a, (uint8_t)0x01); // subtract one plus borrow to move floatey number,
    smb_write(e, FlagpoleFNum_Y_Pos, e->a); // and store vertical coordinate here

SkipScore: // jump to skip ahead and draw flag and floatey number
    goto FPGfx;

GiveFPScr: // get score offset from earlier (when player touched flagpole)
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)FlagpoleScore));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FlagpoleScoreMods + e->y))); // get amount to award player points
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(FlagpoleScoreDigits + e->y))); // get digit with which to award points
    smb_write(e, (DigitModifier + e->x), e->a); // store in digit modifier
    smb_push_ret(e, 189); goto AddToScore; Return_189: // do sub to award player points depending on height of collision
    smb_set(e, &e->a, (uint8_t)0x05);
    smb_write(e, GameEngineSubroutine, e->a); // set to run end-of-level subroutine on next frame

FPGfx: // get offscreen information
    smb_push_ret(e, 190); goto GetEnemyOffscreenBits; Return_190:
    smb_push_ret(e, 191); goto RelativeEnemyPosition; Return_191: // get relative coordinates
    smb_push_ret(e, 192); goto FlagpoleGfxHandler; Return_192: // draw flagpole flag and floatey number

ExitFlagP:
    goto Return;

//------------------------------------------------------------------------

JumpspringHandler:
    smb_push_ret(e, 193); goto GetEnemyOffscreenBits; Return_193: // get offscreen information
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // check master timer control
    if ((!e->z)) goto DrawJSpr;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)JumpspringAnimCtrl)); // check jumpspring frame control
    if (e->z) goto DrawJSpr;
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_dec(e, &e->y); // subtract one from frame control,
    smb_set(e, &e->a, (uint8_t)e->y); // the only way a poor nmos 6502 can
    smb_and(e, &e->a, (uint8_t)0b00000010); // mask out all but d1, original value still in Y
    if ((!e->z)) goto DownJSpr;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Player_Y_Position, &tmp); smb_inc(e, p_tmp); }
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Player_Y_Position, &tmp); smb_inc(e, p_tmp); } // move player's vertical position down two pixels
    goto PosJSpr; // skip to next part

DownJSpr: // move player's vertical position up two pixels
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Player_Y_Position, &tmp); smb_dec(e, p_tmp); }
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Player_Y_Position, &tmp); smb_dec(e, p_tmp); }

PosJSpr: // get permanent vertical position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Jumpspring_FixedYPos + e->x)));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Jumpspring_Y_PosData + e->y))); // add value using frame control as offset
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // store as new vertical position
    smb_compare(e, e->y, 0x01); // check frame control offset (second frame is $00)
    if ((!e->c)) goto BounceJS;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)A_B_Buttons));
    smb_and(e, &e->a, (uint8_t)A_Button); // check saved controller bits for A button press
    if (e->z) goto BounceJS;
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PreviousA_B_Buttons)); // check for A button pressed in previous frame
    if ((!e->z)) goto BounceJS;
    smb_set(e, &e->a, (uint8_t)0xf4);
    smb_write(e, JumpspringForce, e->a); // otherwise write new jumpspring force here

BounceJS: // check frame control offset again
    smb_compare(e, e->y, 0x03);
    if ((!e->z)) goto DrawJSpr;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)JumpspringForce));
    smb_write(e, Player_Y_Speed, e->a); // store jumpspring force as player's new vertical speed
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, JumpspringAnimCtrl, e->a); // initialize jumpspring frame control

DrawJSpr: // get jumpspring's relative coordinates
    smb_push_ret(e, 194); goto RelativeEnemyPosition; Return_194:
    smb_push_ret(e, 195); goto EnemyGfxHandler; Return_195: // draw jumpspring
    smb_push_ret(e, 196); goto OffscreenBoundsCheck; Return_196: // check to see if we need to kill it
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)JumpspringAnimCtrl)); // if frame control at zero, don't bother
    if (e->z) goto ExJSpring;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)JumpspringTimer));
    if ((!e->z)) goto ExJSpring;
    smb_set(e, &e->a, (uint8_t)0x04);
    smb_write(e, JumpspringTimer, e->a); // otherwise initialize jumpspring timer
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)JumpspringAnimCtrl, &tmp); smb_inc(e, p_tmp); } // increment frame control to animate jumpspring

ExJSpring: // leave
    goto Return;

//------------------------------------------------------------------------

Setup_Vine:
    smb_set(e, &e->a, (uint8_t)VineObject); // load identifier for vine object
    smb_write(e, (Enemy_ID + e->x), e->a); // store in buffer
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_Flag + e->x), e->a); // set flag for enemy object buffer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_PageLoc + e->y)));
    smb_write(e, (Enemy_PageLoc + e->x), e->a); // copy page location from previous object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_X_Position + e->y)));
    smb_write(e, (Enemy_X_Position + e->x), e->a); // copy horizontal coordinate from previous object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_Y_Position + e->y)));
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // copy vertical coordinate from previous object
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)VineFlagOffset)); // load vine flag/offset to next available vine slot
    if ((!e->z)) goto NextVO;
    smb_write(e, VineStart_Y_Position, e->a); // otherwise store vertical coordinate here

NextVO: // store object offset to next available vine slot
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_write(e, (VineObjOffset + e->y), e->a); // using vine flag as offset
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)VineFlagOffset, &tmp); smb_inc(e, p_tmp); } // increment vine flag offset
    smb_set(e, &e->a, (uint8_t)Sfx_GrowVine);
    smb_write(e, Square2SoundQueue, e->a); // load vine grow sound
    goto Return;

//------------------------------------------------------------------------

VineObjectHandler:
    smb_compare(e, e->x, 0x05); // check enemy offset for special use slot
    if ((!e->z)) goto ExitVH;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)VineFlagOffset));
    smb_dec(e, &e->y); // decrement vine flag in Y, use as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VineHeight));
    smb_compare(e, e->a, smb_read(e, (uint16_t)(VineHeightData + e->y))); // if vine has reached certain height,
    if (e->z) goto RunVSubs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_shr(e, &e->a, 1); // shift d1 into carry
    smb_shr(e, &e->a, 1);
    if ((!e->c)) goto RunVSubs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + 5)));
    smb_sub(e, &e->a, (uint8_t)0x01); // subtract vertical position of vine
    smb_write(e, (Enemy_Y_Position + 5), e->a); // one pixel every frame it's time
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)VineHeight, &tmp); smb_inc(e, p_tmp); } // increment vine height

RunVSubs: // if vine still very small,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VineHeight));
    smb_compare(e, e->a, 0x08); // branch to leave
    if ((!e->c)) goto ExitVH;
    smb_push_ret(e, 197); goto RelativeEnemyPosition; Return_197: // get relative coordinates of vine,
    smb_push_ret(e, 198); goto GetEnemyOffscreenBits; Return_198: // and any offscreen bits
    smb_set(e, &e->y, (uint8_t)0x00); // initialize offset used in draw vine sub

VDrawLoop: // draw vine
    smb_push_ret(e, 199); goto DrawVine; Return_199:
    smb_inc(e, &e->y); // increment offset
    smb_compare(e, e->y, smb_read(e, (uint16_t)VineFlagOffset)); // if offset in Y and offset here
    if ((!e->z)) goto VDrawLoop;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_OffscreenBits));
    smb_and(e, &e->a, (uint8_t)0b00001100); // mask offscreen bits
    if (e->z) goto WrCMTile;
    smb_dec(e, &e->y); // otherwise decrement Y to get proper offset again

KillVine: // get enemy object offset for this vine object
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(VineObjOffset + e->y)));
    smb_push_ret(e, 200); goto EraseEnemyObject; Return_200: // kill this vine object
    smb_dec(e, &e->y); // decrement Y
    if ((!e->n)) goto KillVine;
    smb_write(e, VineFlagOffset, e->a); // initialize vine flag/offset
    smb_write(e, VineHeight, e->a); // initialize vine height

WrCMTile: // check vine height
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VineHeight));
    smb_compare(e, e->a, 0x20); // if vine small (less than 32 pixels tall)
    if ((!e->c)) goto ExitVH;
    smb_set(e, &e->x, (uint8_t)0x06); // set offset in X to last enemy slot
    smb_set(e, &e->a, (uint8_t)0x01); // set A to obtain horizontal in $04, but we don't care
    smb_set(e, &e->y, (uint8_t)0x1b); // set Y to offset to get block at ($04, $10) of coordinates
    smb_push_ret(e, 201); goto BlockBufferCollision; Return_201: // do a sub to get block buffer address set, return contents
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x02));
    smb_compare(e, e->y, 0xd0); // if vertical high nybble offset beyond extent of
    if (e->c) goto ExitVH;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)0x06) + e->y))); // otherwise check contents of block buffer at
    if ((!e->z)) goto ExitVH;
    smb_set(e, &e->a, (uint8_t)0x26);
    smb_write(e, (smb_w(e, (uint16_t)0x06) + e->y), e->a); // otherwise, write climbing metatile to block buffer

ExitVH: // get enemy object offset and leave
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

ProcessCannons:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType)); // get area type
    if (e->z) goto ExCannon;
    smb_set(e, &e->x, (uint8_t)0x02);

ThreeSChk: // start at third enemy slot
    smb_write(e, ObjectOffset, e->x);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->x))); // check enemy buffer flag
    if ((!e->z)) goto Chk_BB;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PseudoRandomBitReg + 1) + e->x))); // otherwise get part of LSFR
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode)); // get secondary hard mode flag, use as offset
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(CannonBitmasks + e->y))); // mask out bits of LSFR as decided by flag
    smb_compare(e, e->a, 0x06); // check to see if lower nybble is above certain value
    if (e->c) goto Chk_BB;
    smb_set(e, &e->y, (uint8_t)e->a); // transfer masked contents of LSFR to Y as pseudorandom offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Cannon_PageLoc + e->y))); // get page location
    if (e->z) goto Chk_BB;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Cannon_Timer + e->y))); // get cannon timer
    if (e->z) goto FireCannon;
    smb_sub(e, &e->a, (uint8_t)0x00); // otherwise subtract borrow (note carry will always be clear here)
    smb_write(e, (Cannon_Timer + e->y), e->a); // to count timer down
    goto Chk_BB; // then jump ahead to check enemy

FireCannon:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if master timer control set,
    if ((!e->z)) goto Chk_BB;
    smb_set(e, &e->a, (uint8_t)0x0e); // otherwise we start creating one
    smb_write(e, (Cannon_Timer + e->y), e->a); // first, reset cannon timer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Cannon_PageLoc + e->y))); // get page location of cannon
    smb_write(e, (Enemy_PageLoc + e->x), e->a); // save as page location of bullet bill
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Cannon_X_Position + e->y))); // get horizontal coordinate of cannon
    smb_write(e, (Enemy_X_Position + e->x), e->a); // save as horizontal coordinate of bullet bill
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Cannon_Y_Position + e->y))); // get vertical coordinate of cannon
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x08); // subtract eight pixels (because enemies are 24 pixels tall)
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // save as vertical coordinate of bullet bill
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_Y_HighPos + e->x), e->a); // set vertical high byte of bullet bill
    smb_write(e, (Enemy_Flag + e->x), e->a); // set buffer flag
    smb_shr(e, &e->a, 1); // shift right once to init A
    smb_write(e, (Enemy_State + e->x), e->a); // then initialize enemy's state
    smb_set(e, &e->a, (uint8_t)0x09);
    smb_write(e, (Enemy_BoundBoxCtrl + e->x), e->a); // set bounding box size control for bullet bill
    smb_set(e, &e->a, (uint8_t)BulletBill_CannonVar);
    smb_write(e, (Enemy_ID + e->x), e->a); // load identifier for bullet bill (cannon variant)
    goto Next3Slt; // move onto next slot

Chk_BB: // check enemy identifier for bullet bill (cannon variant)
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, BulletBill_CannonVar);
    if ((!e->z)) goto Next3Slt;
    smb_push_ret(e, 202); goto OffscreenBoundsCheck; Return_202: // otherwise, check to see if it went offscreen
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->x))); // check enemy buffer flag
    if (e->z) goto Next3Slt;
    smb_push_ret(e, 203); goto GetEnemyOffscreenBits; Return_203: // otherwise, get offscreen information
    smb_push_ret(e, 204); goto BulletBillHandler; Return_204: // then do sub to handle bullet bill

Next3Slt: // move onto next slot
    smb_dec(e, &e->x);
    if ((!e->n)) goto ThreeSChk;

ExCannon: // then leave
    goto Return;

//------------------------------------------------------------------------

BulletBillHandler:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if master timer control set,
    if ((!e->z)) goto RunBBSubs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    if ((!e->z)) goto ChkDSte;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_OffscreenBits)); // otherwise load offscreen bits
    smb_and(e, &e->a, (uint8_t)0b00001100); // mask out bits
    smb_compare(e, e->a, 0b00001100); // check to see if all bits are set
    if (e->z) goto KillBB;
    smb_set(e, &e->y, (uint8_t)0x01); // set to move right by default
    smb_push_ret(e, 205); goto PlayerEnemyDiff; Return_205: // get horizontal difference between player and bullet bill
    if (e->n) goto SetupBB;
    smb_inc(e, &e->y); // otherwise increment to move left

SetupBB: // set bullet bill's moving direction
    smb_write(e, (Enemy_MovingDir + e->x), e->y);
    smb_dec(e, &e->y); // decrement to use as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BulletBillXSpdData + e->y))); // get horizontal speed based on moving direction
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // and store it
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // get horizontal difference
    smb_add(e, &e->a, (uint8_t)0x28); // add 40 pixels
    smb_compare(e, e->a, 0x50); // if less than a certain amount, player is too close
    if ((!e->c)) goto KillBB;
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_State + e->x), e->a); // otherwise set bullet bill's state
    smb_set(e, &e->a, (uint8_t)0x0a);
    smb_write(e, (EnemyFrameTimer + e->x), e->a); // set enemy frame timer
    smb_set(e, &e->a, (uint8_t)Sfx_Blast);
    smb_write(e, Square2SoundQueue, e->a); // play fireworks/gunfire sound

ChkDSte: // check enemy state for d5 set
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00100000);
    if (e->z) goto BBFly;
    smb_push_ret(e, 206); goto MoveD_EnemyVertically; Return_206: // otherwise do sub to move bullet bill vertically

BBFly: // do sub to move bullet bill horizontally
    smb_push_ret(e, 207); goto MoveEnemyHorizontally; Return_207:

RunBBSubs: // get offscreen information
    smb_push_ret(e, 208); goto GetEnemyOffscreenBits; Return_208:
    smb_push_ret(e, 209); goto RelativeEnemyPosition; Return_209: // get relative coordinates
    smb_push_ret(e, 210); goto GetEnemyBoundBox; Return_210: // get bounding box coordinates
    smb_push_ret(e, 211); goto PlayerEnemyCollision; Return_211: // handle player to enemy collisions
    goto EnemyGfxHandler; // draw the bullet bill and leave

KillBB: // kill bullet bill and leave
    smb_push_ret(e, 212); goto EraseEnemyObject; Return_212:
    goto Return;

//------------------------------------------------------------------------

SpawnHammerObj:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PseudoRandomBitReg + 1))); // get pseudorandom bits from
    smb_and(e, &e->a, (uint8_t)0b00000111); // second part of LSFR
    if ((!e->z)) goto SetMOfs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PseudoRandomBitReg + 1)));
    smb_and(e, &e->a, (uint8_t)0b00001000); // get d3 from same part of LSFR

SetMOfs: // use either d3 or d2-d0 for offset here
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_State + e->y))); // if any values loaded in
    if ((!e->z)) goto NoHammer;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(HammerEnemyOfsData + e->y))); // get offset of enemy slot to check using Y as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->x))); // check enemy buffer flag at offset
    if ((!e->z)) goto NoHammer;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get original enemy object offset
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_write(e, (HammerEnemyOffset + e->y), e->a); // save here
    smb_set(e, &e->a, (uint8_t)0x90);
    smb_write(e, (Misc_State + e->y), e->a); // save hammer's state here
    smb_set(e, &e->a, (uint8_t)0x07);
    smb_write(e, (Misc_BoundBoxCtrl + e->y), e->a); // set something else entirely, here
    e->c = (uint8_t)1; // return with carry set
    goto Return;

//------------------------------------------------------------------------

NoHammer: // get original enemy object offset
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    e->c = (uint8_t)0; // return with carry clear
    goto Return;

//------------------------------------------------------------------------

ProcHammerObj:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if master timer control set
    if ((!e->z)) goto RunHSubs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_State + e->x))); // otherwise get hammer's state
    smb_and(e, &e->a, (uint8_t)0b01111111); // mask out d7
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(HammerEnemyOffset + e->x))); // get enemy object offset that spawned this hammer
    smb_compare(e, e->a, 0x02); // check hammer's state
    if (e->z) goto SetHSpd;
    if (e->c) goto SetHPos;
    smb_set(e, &e->a, (uint8_t)e->x);
    e->c = (uint8_t)0; // add 13 bytes to use
    smb_add(e, &e->a, (uint8_t)0x0d); // proper misc object
    smb_set(e, &e->x, (uint8_t)e->a); // return offset to X
    smb_set(e, &e->a, (uint8_t)0x10);
    smb_write(e, 0x00, e->a); // set downward movement force
    smb_set(e, &e->a, (uint8_t)0x0f);
    smb_write(e, 0x01, e->a); // set upward movement force (not used)
    smb_set(e, &e->a, (uint8_t)0x04);
    smb_write(e, 0x02, e->a); // set maximum vertical speed
    smb_set(e, &e->a, (uint8_t)0x00); // set A to impose gravity on hammer
    smb_push_ret(e, 213); goto ImposeGravity; Return_213: // do sub to impose gravity on hammer and move vertically
    smb_push_ret(e, 214); goto MoveObjectHorizontally; Return_214: // do sub to move it horizontally
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get original misc object offset
    goto RunAllH; // branch to essential subroutines

SetHSpd:
    smb_set(e, &e->a, (uint8_t)0xfe);
    smb_write(e, (Misc_Y_Speed + e->x), e->a); // set hammer's vertical speed
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->y))); // get enemy object state
    smb_and(e, &e->a, (uint8_t)0b11110111); // mask out d3
    smb_write(e, (Enemy_State + e->y), e->a); // store new state
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(Enemy_MovingDir + e->y))); // get enemy's moving direction
    smb_dec(e, &e->x); // decrement to use as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(HammerXSpdData + e->x))); // get proper speed to use based on moving direction
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // reobtain hammer's buffer offset
    smb_write(e, (Misc_X_Speed + e->x), e->a); // set hammer's horizontal speed

SetHPos: // decrement hammer's state
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Misc_State + e->x), &tmp); smb_dec(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->y))); // get enemy's horizontal position
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x02); // set position 2 pixels to the right
    smb_write(e, (Misc_X_Position + e->x), e->a); // store as hammer's horizontal position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->y))); // get enemy's page location
    smb_add(e, &e->a, (uint8_t)0x00); // add carry
    smb_write(e, (Misc_PageLoc + e->x), e->a); // store as hammer's page location
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->y))); // get enemy's vertical position
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x0a); // move position 10 pixels upward
    smb_write(e, (Misc_Y_Position + e->x), e->a); // store as hammer's vertical position
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Misc_Y_HighPos + e->x), e->a); // set hammer's vertical high byte
    if ((!e->z)) goto RunHSubs;

RunAllH: // handle collisions
    smb_push_ret(e, 215); goto PlayerHammerCollision; Return_215:

RunHSubs: // get offscreen information
    smb_push_ret(e, 216); goto GetMiscOffscreenBits; Return_216:
    smb_push_ret(e, 217); goto RelativeMiscPosition; Return_217: // get relative coordinates
    smb_push_ret(e, 218); goto GetMiscBoundBox; Return_218: // get bounding box coordinates
    smb_push_ret(e, 219); goto DrawHammer; Return_219: // draw the hammer
    goto Return; // and we are done here

//------------------------------------------------------------------------

CoinBlock:
    smb_push_ret(e, 220); goto FindEmptyMiscSlot; Return_220: // set offset for empty or last misc object buffer slot
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_PageLoc + e->x))); // get page location of block object
    smb_write(e, (Misc_PageLoc + e->y), e->a); // store as page location of misc object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_X_Position + e->x))); // get horizontal coordinate of block object
    smb_or(e, &e->a, (uint8_t)0x05); // add 5 pixels
    smb_write(e, (Misc_X_Position + e->y), e->a); // store as horizontal coordinate of misc object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_Y_Position + e->x))); // get vertical coordinate of block object
    smb_sub(e, &e->a, (uint8_t)0x10); // subtract 16 pixels
    smb_write(e, (Misc_Y_Position + e->y), e->a); // store as vertical coordinate of misc object
    goto JCoinC; // jump to rest of code as applies to this misc object

SetupJumpCoin:
    smb_push_ret(e, 221); goto FindEmptyMiscSlot; Return_221: // set offset for empty or last misc object buffer slot
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_PageLoc2 + e->x))); // get page location saved earlier
    smb_write(e, (Misc_PageLoc + e->y), e->a); // and save as page location for misc object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x06)); // get low byte of block buffer offset
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1); // multiply by 16 to use lower nybble
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_or(e, &e->a, (uint8_t)0x05); // add five pixels
    smb_write(e, (Misc_X_Position + e->y), e->a); // save as horizontal coordinate for misc object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // get vertical high nybble offset from earlier
    smb_add(e, &e->a, (uint8_t)0x20); // add 32 pixels for the status bar
    smb_write(e, (Misc_Y_Position + e->y), e->a); // store as vertical coordinate

JCoinC:
    smb_set(e, &e->a, (uint8_t)0xfb);
    smb_write(e, (Misc_Y_Speed + e->y), e->a); // set vertical speed
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Misc_Y_HighPos + e->y), e->a); // set vertical high byte
    smb_write(e, (Misc_State + e->y), e->a); // set state for misc object
    smb_write(e, Square2SoundQueue, e->a); // load coin grab sound
    smb_write(e, ObjectOffset, e->x); // store current control bit as misc object offset
    smb_push_ret(e, 222); goto GiveOneCoin; Return_222: // update coin tally on the screen and coin amount variable
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)CoinTallyFor1Ups, &tmp); smb_inc(e, p_tmp); } // increment coin tally used to activate 1-up block flag
    goto Return;

//------------------------------------------------------------------------

FindEmptyMiscSlot:
    smb_set(e, &e->y, (uint8_t)0x08); // start at end of misc objects buffer

FMiscLoop: // get misc object state
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_State + e->y)));
    if (e->z) goto UseMiscS;
    smb_dec(e, &e->y); // decrement offset
    smb_compare(e, e->y, 0x05); // do this for three slots
    if ((!e->z)) goto FMiscLoop;
    smb_set(e, &e->y, (uint8_t)0x08); // if no empty slots found, use last slot

UseMiscS: // store offset of misc object buffer here (residual)
    smb_write(e, JumpCoinMiscOffset, e->y);
    goto Return;

//------------------------------------------------------------------------

MiscObjectsCore:
    smb_set(e, &e->x, (uint8_t)0x08); // set at end of misc object buffer

MiscLoop: // store misc object offset here
    smb_write(e, ObjectOffset, e->x);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_State + e->x))); // check misc object state
    if (e->z) goto MiscLoopBack;
    smb_shl(e, &e->a, 1); // otherwise shift d7 into carry
    if ((!e->c)) goto ProcJumpCoin;
    smb_push_ret(e, 223); goto ProcHammerObj; Return_223: // otherwise go to process hammer,
    goto MiscLoopBack; // then check next slot

ProcJumpCoin:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Misc_State + e->x))); // check misc object state
    smb_dec(e, &e->y); // decrement to see if it's set to 1
    if (e->z) goto JCoinRun;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Misc_State + e->x), &tmp); smb_inc(e, p_tmp); } // otherwise increment state to either start off or as timer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_X_Position + e->x))); // get horizontal coordinate for misc object
    e->c = (uint8_t)0; // whether its jumping coin (state 0 only) or floatey number
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScrollAmount)); // add current scroll speed
    smb_write(e, (Misc_X_Position + e->x), e->a); // store as new horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_PageLoc + e->x))); // get page location
    smb_add(e, &e->a, (uint8_t)0x00); // add carry
    smb_write(e, (Misc_PageLoc + e->x), e->a); // store as new page location
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_State + e->x)));
    smb_compare(e, e->a, 0x30); // check state of object for preset value
    if ((!e->z)) goto RunJCSubs;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (Misc_State + e->x), e->a); // otherwise nullify object state
    goto MiscLoopBack; // and move onto next slot

JCoinRun:
    smb_set(e, &e->a, (uint8_t)e->x);
    e->c = (uint8_t)0; // add 13 bytes to offset for next subroutine
    smb_add(e, &e->a, (uint8_t)0x0d);
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)0x50); // set downward movement amount
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)0x06); // set maximum vertical speed
    smb_write(e, 0x02, e->a);
    smb_shr(e, &e->a, 1); // divide by 2 and set
    smb_write(e, 0x01, e->a); // as upward movement amount (apparently residual)
    smb_set(e, &e->a, (uint8_t)0x00); // set A to impose gravity on jumping coin
    smb_push_ret(e, 224); goto ImposeGravity; Return_224: // do sub to move coin vertically and impose gravity on it
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get original misc object offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_Y_Speed + e->x))); // check vertical speed
    smb_compare(e, e->a, 0x05);
    if ((!e->z)) goto RunJCSubs;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Misc_State + e->x), &tmp); smb_inc(e, p_tmp); } // otherwise increment state to change to floatey number

RunJCSubs: // get relative coordinates
    smb_push_ret(e, 225); goto RelativeMiscPosition; Return_225:
    smb_push_ret(e, 226); goto GetMiscOffscreenBits; Return_226: // get offscreen information
    smb_push_ret(e, 227); goto GetMiscBoundBox; Return_227: // get bounding box coordinates (why?)
    smb_push_ret(e, 228); goto JCoinGfxHandler; Return_228: // draw the coin or floatey number

MiscLoopBack:
    smb_dec(e, &e->x); // decrement misc object offset
    if ((!e->n)) goto MiscLoop;
    goto Return; // then leave

//------------------------------------------------------------------------

GiveOneCoin:
    smb_set(e, &e->a, (uint8_t)0x01); // set digit modifier to add 1 coin
    smb_write(e, (DigitModifier + 5), e->a); // to the current player's coin tally
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)CurrentPlayer)); // get current player on the screen
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(CoinTallyOffsets + e->x))); // get offset for player's coin tally
    smb_push_ret(e, 229); goto DigitsMathRoutine; Return_229: // update the coin tally
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)CoinTally, &tmp); smb_inc(e, p_tmp); } // increment onscreen player's coin amount
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CoinTally));
    smb_compare(e, e->a, 100); // does player have 100 coins yet?
    if ((!e->z)) goto CoinPoints;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, CoinTally, e->a); // otherwise, reinitialize coin amount
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)NumberofLives, &tmp); smb_inc(e, p_tmp); } // give the player an extra life
    smb_set(e, &e->a, (uint8_t)Sfx_ExtraLife);
    smb_write(e, Square2SoundQueue, e->a); // play 1-up sound

CoinPoints:
    smb_set(e, &e->a, (uint8_t)0x02); // set digit modifier to award
    smb_write(e, (DigitModifier + 4), e->a); // 200 points to the player

AddToScore:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)CurrentPlayer)); // get current player
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(ScoreOffsets + e->x))); // get offset for player's score
    smb_push_ret(e, 230); goto DigitsMathRoutine; Return_230: // update the score internally with value in digit modifier

GetSBNybbles:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)CurrentPlayer)); // get current player
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(StatusBarNybbles + e->y))); // get nybbles based on player, use to update score and coins

UpdateNumber:
    smb_push_ret(e, 231); goto PrintStatusBarNumbers; Return_231: // print status bar numbers based on nybbles, whatever they be
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((VRAM_Buffer1 - 6) + e->y))); // check highest digit of score
    if ((!e->z)) goto NoZSup;
    smb_set(e, &e->a, (uint8_t)0x24);
    smb_write(e, ((VRAM_Buffer1 - 6) + e->y), e->a);

NoZSup: // get enemy object buffer offset
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

SetupPowerUp:
    smb_set(e, &e->a, (uint8_t)PowerUpObject); // load power-up identifier into
    smb_write(e, (Enemy_ID + 5), e->a); // special use slot of enemy object buffer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_PageLoc + e->x))); // store page location of block object
    smb_write(e, (Enemy_PageLoc + 5), e->a); // as page location of power-up object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_X_Position + e->x))); // store horizontal coordinate of block object
    smb_write(e, (Enemy_X_Position + 5), e->a); // as horizontal coordinate of power-up object
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_Y_HighPos + 5), e->a); // set vertical high byte of power-up object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_Y_Position + e->x))); // get vertical coordinate of block object
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x08); // subtract 8 pixels
    smb_write(e, (Enemy_Y_Position + 5), e->a); // and use as vertical coordinate of power-up object

PwrUpJmp: // this is a residual jump point in enemy object jump table
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_State + 5), e->a); // set power-up object's state
    smb_write(e, (Enemy_Flag + 5), e->a); // set buffer flag
    smb_set(e, &e->a, (uint8_t)0x03);
    smb_write(e, (Enemy_BoundBoxCtrl + 5), e->a); // set bounding box size control for power-up object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PowerUpType));
    smb_compare(e, e->a, 0x02); // check currently loaded power-up type
    if (e->c) goto PutBehind;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerStatus)); // otherwise check player's current status
    smb_compare(e, e->a, 0x02);
    if ((!e->c)) goto StrType;
    smb_shr(e, &e->a, 1); // otherwise shift right to force fire flower type

StrType: // store type here
    smb_write(e, PowerUpType, e->a);

PutBehind:
    smb_set(e, &e->a, (uint8_t)0b00100000);
    smb_write(e, (Enemy_SprAttrib + 5), e->a); // set background priority bit
    smb_set(e, &e->a, (uint8_t)Sfx_GrowPowerUp);
    smb_write(e, Square2SoundQueue, e->a); // load power-up reveal sound and leave
    goto Return;

//------------------------------------------------------------------------

PowerUpObjHandler:
    smb_set(e, &e->x, (uint8_t)0x05); // set object offset for last slot in enemy object buffer
    smb_write(e, ObjectOffset, e->x);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + 5))); // check power-up object's state
    if (e->z) goto ExitPUp;
    smb_shl(e, &e->a, 1); // shift to check if d7 was set in object state
    if ((!e->c)) goto GrowThePowerUp;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if master timer control set,
    if ((!e->z)) goto RunPUSubs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PowerUpType)); // check power-up type
    if (e->z) goto ShroomM;
    smb_compare(e, e->a, 0x03);
    if (e->z) goto ShroomM;
    smb_compare(e, e->a, 0x02);
    if ((!e->z)) goto RunPUSubs;
    smb_push_ret(e, 232); goto MoveJumpingEnemy; Return_232: // otherwise impose gravity on star power-up and make it jump
    smb_push_ret(e, 233); goto EnemyJump; Return_233: // note that green paratroopa shares the same code here
    goto RunPUSubs; // then jump to other power-up subroutines

ShroomM: // do sub to make mushrooms move
    smb_push_ret(e, 234); goto MoveNormalEnemy; Return_234:
    smb_push_ret(e, 235); goto EnemyToBGCollisionDet; Return_235: // deal with collisions
    goto RunPUSubs; // run the other subroutines

GrowThePowerUp:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_and(e, &e->a, (uint8_t)0x03); // mask out all but 2 LSB
    if ((!e->z)) goto ChkPUSte;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_Y_Position + 5), &tmp); smb_dec(e, p_tmp); } // otherwise decrement vertical coordinate slowly
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + 5))); // load power-up object state
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_State + 5), &tmp); smb_inc(e, p_tmp); } // increment state for next frame (to make power-up rise)
    smb_compare(e, e->a, 0x11); // if power-up object state not yet past 16th pixel,
    if ((!e->c)) goto ChkPUSte;
    smb_set(e, &e->a, (uint8_t)0x10);
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // otherwise set horizontal speed
    smb_set(e, &e->a, (uint8_t)0b10000000);
    smb_write(e, (Enemy_State + 5), e->a); // and then set d7 in power-up object's state
    smb_shl(e, &e->a, 1); // shift once to init A
    smb_write(e, (Enemy_SprAttrib + 5), e->a); // initialize background priority bit set here
    smb_rol(e, &e->a); // rotate A to set right moving direction
    smb_write(e, (Enemy_MovingDir + e->x), e->a); // set moving direction

ChkPUSte: // check power-up object's state
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + 5)));
    smb_compare(e, e->a, 0x06); // for if power-up has risen enough
    if ((!e->c)) goto ExitPUp;

RunPUSubs: // get coordinates relative to screen
    smb_push_ret(e, 236); goto RelativeEnemyPosition; Return_236:
    smb_push_ret(e, 237); goto GetEnemyOffscreenBits; Return_237: // get offscreen bits
    smb_push_ret(e, 238); goto GetEnemyBoundBox; Return_238: // get bounding box coordinates
    smb_push_ret(e, 239); goto DrawPowerUp; Return_239: // draw the power-up object
    smb_push_ret(e, 240); goto PlayerEnemyCollision; Return_240: // check for collision with player
    smb_push_ret(e, 241); goto OffscreenBoundsCheck; Return_241: // check to see if it went offscreen

ExitPUp: // and we're done
    goto Return;

//------------------------------------------------------------------------

PlayerHeadCollision:
    smb_pha(e); // store metatile number to stack
    smb_set(e, &e->a, (uint8_t)0x11); // load unbreakable block object state by default
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)SprDataOffset_Ctrl)); // load offset control bit here
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)PlayerSize)); // check player's size
    if ((!e->z)) goto DBlockSte;
    smb_set(e, &e->a, (uint8_t)0x12); // otherwise load breakable block object state

DBlockSte: // store into block object buffer
    smb_write(e, (Block_State + e->x), e->a);
    smb_push_ret(e, 242); goto DestroyBlockMetatile; Return_242: // store blank metatile in vram buffer to write to name table
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)SprDataOffset_Ctrl)); // load offset control bit
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // get vertical high nybble offset used in block buffer routine
    smb_write(e, (Block_Orig_YPos + e->x), e->a); // set as vertical coordinate for block object
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x06)); // get low byte of block buffer address used in same routine
    smb_write(e, (Block_BBuf_Low + e->x), e->a); // save as offset here to be used later
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)0x06) + e->y))); // get contents of block buffer at old address at $06, $07
    smb_push_ret(e, 243); goto BlockBumpedChk; Return_243: // do a sub to check which block player bumped head on
    smb_write(e, 0x00, e->a); // store metatile here
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)PlayerSize)); // check player's size
    if ((!e->z)) goto ChkBrick;
    smb_set(e, &e->a, (uint8_t)e->y); // otherwise init A (note: big = 0)

ChkBrick: // if no match was found in previous sub, skip ahead
    if ((!e->c)) goto PutMTileB;
    smb_set(e, &e->y, (uint8_t)0x11); // otherwise load unbreakable state into block object buffer
    smb_write(e, (Block_State + e->x), e->y); // note this applies to both player sizes
    smb_set(e, &e->a, (uint8_t)0xc4); // load empty block metatile into A for now
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x00)); // get metatile from before
    smb_compare(e, e->y, 0x58); // is it brick with coins (with line)?
    if (e->z) goto StartBTmr;
    smb_compare(e, e->y, 0x5d); // is it brick with coins (without line)?
    if ((!e->z)) goto PutMTileB;

StartBTmr: // check brick coin timer flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BrickCoinTimerFlag));
    if ((!e->z)) goto ContBTmr;
    smb_set(e, &e->a, (uint8_t)0x0b);
    smb_write(e, BrickCoinTimer, e->a); // if not set, set brick coin timer
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)BrickCoinTimerFlag, &tmp); smb_inc(e, p_tmp); } // and set flag linked to it

ContBTmr: // check brick coin timer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BrickCoinTimer));
    if ((!e->z)) goto PutOldMT;
    smb_set(e, &e->y, (uint8_t)0xc4); // otherwise use empty block metatile

PutOldMT: // put metatile into A
    smb_set(e, &e->a, (uint8_t)e->y);

PutMTileB: // store whatever metatile be appropriate here
    smb_write(e, (Block_Metatile + e->x), e->a);
    smb_push_ret(e, 244); goto InitBlock_XY_Pos; Return_244: // get block object horizontal coordinates saved
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x02)); // get vertical high nybble offset
    smb_set(e, &e->a, (uint8_t)0x23);
    smb_write(e, (smb_w(e, (uint16_t)0x06) + e->y), e->a); // write blank metatile $23 to block buffer
    smb_set(e, &e->a, (uint8_t)0x10);
    smb_write(e, BlockBounceTimer, e->a); // set block bounce timer
    smb_pla(e); // pull original metatile from stack
    smb_write(e, 0x05, e->a); // and save here
    smb_set(e, &e->y, (uint8_t)0x00); // set default offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CrouchingFlag)); // is player crouching?
    if ((!e->z)) goto SmallBP;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerSize)); // is player big?
    if (e->z) goto BigBP;

SmallBP: // increment for small or big and crouching
    smb_inc(e, &e->y);

BigBP: // get player's vertical coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BlockYPosAdderData + e->y))); // add value determined by size
    smb_and(e, &e->a, (uint8_t)0xf0); // mask out low nybble to get 16-pixel correspondence
    smb_write(e, (Block_Y_Position + e->x), e->a); // save as vertical coordinate for block object
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Block_State + e->x))); // get block object state
    smb_compare(e, e->y, 0x11);
    if (e->z) goto Unbreak;
    smb_push_ret(e, 245); goto BrickShatter; Return_245: // execute code for breakable brick
    goto InvOBit; // skip subroutine to do last part of code here

Unbreak: // execute code for unbreakable brick or question block
    smb_push_ret(e, 246); goto BumpBlock; Return_246:

InvOBit: // invert control bit used by block objects
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SprDataOffset_Ctrl));
    smb_xor(e, &e->a, (uint8_t)0x01); // and floatey numbers
    smb_write(e, SprDataOffset_Ctrl, e->a);
    goto Return; // leave!

//------------------------------------------------------------------------

InitBlock_XY_Pos:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // get player's horizontal coordinate
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // add eight pixels
    smb_and(e, &e->a, (uint8_t)0xf0); // mask out low nybble to give 16-pixel correspondence
    smb_write(e, (Block_X_Position + e->x), e->a); // save as horizontal coordinate for block object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc));
    smb_add(e, &e->a, (uint8_t)0x00); // add carry to page location of player
    smb_write(e, (Block_PageLoc + e->x), e->a); // save as page location of block object
    smb_write(e, (Block_PageLoc2 + e->x), e->a); // save elsewhere to be used later
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos));
    smb_write(e, (Block_Y_HighPos + e->x), e->a); // save vertical high byte of player into
    goto Return; // vertical high byte of block object and leave

//------------------------------------------------------------------------

BumpBlock:
    smb_push_ret(e, 247); goto CheckTopOfBlock; Return_247: // check to see if there's a coin directly above this block
    smb_set(e, &e->a, (uint8_t)Sfx_Bump);
    smb_write(e, Square1SoundQueue, e->a); // play bump sound
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (Block_X_Speed + e->x), e->a); // initialize horizontal speed for block object
    smb_write(e, (Block_Y_MoveForce + e->x), e->a); // init fractional movement force
    smb_write(e, Player_Y_Speed, e->a); // init player's vertical speed
    smb_set(e, &e->a, (uint8_t)0xfe);
    smb_write(e, (Block_Y_Speed + e->x), e->a); // set vertical speed for block object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x05)); // get original metatile from stack
    smb_push_ret(e, 248); goto BlockBumpedChk; Return_248: // do a sub to check which block player bumped head on
    if ((!e->c)) goto ExitBlockChk;
    smb_set(e, &e->a, (uint8_t)e->y); // move block number to A
    smb_compare(e, e->a, 0x09); // if block number was within 0-8 range,
    if ((!e->c)) goto BlockCode;
    smb_sub(e, &e->a, (uint8_t)0x05); // otherwise subtract 5 for second set to get proper number

BlockCode: // run appropriate subroutine depending on block number
    switch (e->a)
    {
    case 0:
        goto MushFlowerBlock;
    case 1:
        goto CoinBlock;
    case 2:
        goto CoinBlock;
    case 3:
        goto ExtraLifeMushBlock;
    case 4:
        goto MushFlowerBlock;
    case 5:
        goto VineBlock;
    case 6:
        goto StarBlock;
    case 7:
        goto CoinBlock;
    case 8:
        goto ExtraLifeMushBlock;
    }

MushFlowerBlock:
    smb_set(e, &e->a, (uint8_t)0x00); // load mushroom/fire flower into power-up type
    goto Skip_4;

StarBlock:
    smb_set(e, &e->a, (uint8_t)0x02); // load star into power-up type
Skip_4:
    goto Skip_5;

ExtraLifeMushBlock:
    smb_set(e, &e->a, (uint8_t)0x03); // load 1-up mushroom into power-up type
Skip_5:
    smb_write(e, 0x39, e->a); // store correct power-up type
    goto SetupPowerUp;

VineBlock:
    smb_set(e, &e->x, (uint8_t)0x05); // load last slot for enemy object buffer
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SprDataOffset_Ctrl)); // get control bit
    smb_push_ret(e, 249); goto Setup_Vine; Return_249: // set up vine object

ExitBlockChk:
    goto Return; // leave

//------------------------------------------------------------------------

BlockBumpedChk:
    smb_set(e, &e->y, (uint8_t)0x0d); // start at end of metatile data

BumpChkLoop: // check to see if current metatile matches
    smb_compare(e, e->a, smb_read(e, (uint16_t)(BrickQBlockMetatiles + e->y)));
    if (e->z) goto MatchBump;
    smb_dec(e, &e->y); // otherwise move onto next metatile
    if ((!e->n)) goto BumpChkLoop;
    e->c = (uint8_t)0; // if none match, return with carry clear

MatchBump: // note carry is set if found match
    goto Return;

//------------------------------------------------------------------------

BrickShatter:
    smb_push_ret(e, 250); goto CheckTopOfBlock; Return_250: // check to see if there's a coin directly above this block
    smb_set(e, &e->a, (uint8_t)Sfx_BrickShatter);
    smb_write(e, (Block_RepFlag + e->x), e->a); // set flag for block object to immediately replace metatile
    smb_write(e, NoiseSoundQueue, e->a); // load brick shatter sound
    smb_push_ret(e, 251); goto SpawnBrickChunks; Return_251: // create brick chunk objects
    smb_set(e, &e->a, (uint8_t)0xfe);
    smb_write(e, Player_Y_Speed, e->a); // set vertical speed for player
    smb_set(e, &e->a, (uint8_t)0x05);
    smb_write(e, (DigitModifier + 5), e->a); // set digit modifier to give player 50 points
    smb_push_ret(e, 252); goto AddToScore; Return_252: // do sub to update the score
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)SprDataOffset_Ctrl)); // load control bit and leave
    goto Return;

//------------------------------------------------------------------------

CheckTopOfBlock:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)SprDataOffset_Ctrl)); // load control bit
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x02)); // get vertical high nybble offset used in block buffer
    if (e->z) goto TopEx;
    smb_set(e, &e->a, (uint8_t)e->y); // otherwise set to A
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x10); // subtract $10 to move up one row in the block buffer
    smb_write(e, 0x02, e->a); // store as new vertical high nybble offset
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)0x06) + e->y))); // get contents of block buffer in same column, one row up
    smb_compare(e, e->a, 0xc2); // is it a coin? (not underwater)
    if ((!e->z)) goto TopEx;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (smb_w(e, (uint16_t)0x06) + e->y), e->a); // otherwise put blank metatile where coin was
    smb_push_ret(e, 253); goto RemoveCoin_Axe; Return_253: // write blank metatile to vram buffer
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)SprDataOffset_Ctrl)); // get control bit
    smb_push_ret(e, 254); goto SetupJumpCoin; Return_254: // create jumping coin object and update coin variables

TopEx: // leave!
    goto Return;

//------------------------------------------------------------------------

SpawnBrickChunks:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_X_Position + e->x))); // set horizontal coordinate of block object
    smb_write(e, (Block_Orig_XPos + e->x), e->a); // as original horizontal coordinate here
    smb_set(e, &e->a, (uint8_t)0xf0);
    smb_write(e, (Block_X_Speed + e->x), e->a); // set horizontal speed for brick chunk objects
    smb_write(e, ((Block_X_Speed + 2) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0xfa);
    smb_write(e, (Block_Y_Speed + e->x), e->a); // set vertical speed for one
    smb_set(e, &e->a, (uint8_t)0xfc);
    smb_write(e, ((Block_Y_Speed + 2) + e->x), e->a); // set lower vertical speed for the other
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (Block_Y_MoveForce + e->x), e->a); // init fractional movement force for both
    smb_write(e, ((Block_Y_MoveForce + 2) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_PageLoc + e->x)));
    smb_write(e, ((Block_PageLoc + 2) + e->x), e->a); // copy page location
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_X_Position + e->x)));
    smb_write(e, ((Block_X_Position + 2) + e->x), e->a); // copy horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_Y_Position + e->x)));
    e->c = (uint8_t)0; // add 8 pixels to vertical coordinate
    smb_add(e, &e->a, (uint8_t)0x08); // and save as vertical coordinate for one of them
    smb_write(e, ((Block_Y_Position + 2) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0xfa);
    smb_write(e, (Block_Y_Speed + e->x), e->a); // set vertical speed...again??? (redundant)
    goto Return;

//------------------------------------------------------------------------

BlockObjectsCore:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_State + e->x))); // get state of block object
    if (e->z) goto UpdSte;
    smb_and(e, &e->a, (uint8_t)0x0f); // mask out high nybble
    smb_pha(e); // push to stack
    smb_set(e, &e->y, (uint8_t)e->a); // put in Y for now
    smb_set(e, &e->a, (uint8_t)e->x);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x09); // add 9 bytes to offset (note two block objects are created
    smb_set(e, &e->x, (uint8_t)e->a); // when using brick chunks, but only one offset for both)
    smb_dec(e, &e->y); // decrement Y to check for solid block state
    if (e->z) goto BouncingBlockHandler;
    smb_push_ret(e, 255); goto ImposeGravityBlock; Return_255: // do sub to impose gravity on one block object object
    smb_push_ret(e, 256); goto MoveObjectHorizontally; Return_256: // do another sub to move horizontally
    smb_set(e, &e->a, (uint8_t)e->x);
    e->c = (uint8_t)0; // move onto next block object
    smb_add(e, &e->a, (uint8_t)0x02);
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_push_ret(e, 257); goto ImposeGravityBlock; Return_257: // do sub to impose gravity on other block object
    smb_push_ret(e, 258); goto MoveObjectHorizontally; Return_258: // do another sub to move horizontally
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get block object offset used for both
    smb_push_ret(e, 259); goto RelativeBlockPosition; Return_259: // get relative coordinates
    smb_push_ret(e, 260); goto GetBlockOffscreenBits; Return_260: // get offscreen information
    smb_push_ret(e, 261); goto DrawBrickChunks; Return_261: // draw the brick chunks
    smb_pla(e); // get lower nybble of saved state
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Block_Y_HighPos + e->x))); // check vertical high byte of block object
    if (e->z) goto UpdSte;
    smb_pha(e); // otherwise save state back into stack
    smb_set(e, &e->a, (uint8_t)0xf0);
    smb_compare(e, e->a, smb_read(e, (uint16_t)((Block_Y_Position + 2) + e->x))); // check to see if bottom block object went
    if (e->c) goto ChkTop;
    smb_write(e, ((Block_Y_Position + 2) + e->x), e->a); // otherwise set offscreen coordinate

ChkTop: // get top block object's vertical coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_Y_Position + e->x)));
    smb_compare(e, e->a, 0xf0); // see if it went to the bottom of the screen
    smb_pla(e); // pull block object state from stack
    if ((!e->c)) goto UpdSte;
    if (e->c) goto KillBlock;

BouncingBlockHandler:
    smb_push_ret(e, 262); goto ImposeGravityBlock; Return_262: // do sub to impose gravity on block object
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get block object offset
    smb_push_ret(e, 263); goto RelativeBlockPosition; Return_263: // get relative coordinates
    smb_push_ret(e, 264); goto GetBlockOffscreenBits; Return_264: // get offscreen information
    smb_push_ret(e, 265); goto DrawBlock; Return_265: // draw the block
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_Y_Position + e->x))); // get vertical coordinate
    smb_and(e, &e->a, (uint8_t)0x0f); // mask out high nybble
    smb_compare(e, e->a, 0x05); // check to see if low nybble wrapped around
    smb_pla(e); // pull state from stack
    if (e->c) goto UpdSte;
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Block_RepFlag + e->x), e->a); // otherwise set flag to replace metatile

KillBlock: // if branched here, nullify object state
    smb_set(e, &e->a, (uint8_t)0x00);

UpdSte: // store contents of A in block object state
    smb_write(e, (Block_State + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

BlockObjMT_Updater:
    smb_set(e, &e->x, (uint8_t)0x01); // set offset to start with second block object

UpdateLoop: // set offset here
    smb_write(e, ObjectOffset, e->x);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1)); // if vram buffer already being used here,
    if ((!e->z)) goto NextBUpd;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_RepFlag + e->x))); // if flag for block object already clear,
    if (e->z) goto NextBUpd;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_BBuf_Low + e->x))); // get low byte of block buffer
    smb_write(e, 0x06, e->a); // store into block buffer address
    smb_set(e, &e->a, (uint8_t)0x05);
    smb_write(e, 0x07, e->a); // set high byte of block buffer address
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_Orig_YPos + e->x))); // get original vertical coordinate of block object
    smb_write(e, 0x02, e->a); // store here and use as offset to block buffer
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_Metatile + e->x))); // get metatile to be written
    smb_write(e, (smb_w(e, (uint16_t)0x06) + e->y), e->a); // write it to the block buffer
    smb_push_ret(e, 266); goto ReplaceBlockMetatile; Return_266: // do sub to replace metatile where block object is
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (Block_RepFlag + e->x), e->a); // clear block object flag

NextBUpd: // decrement block object offset
    smb_dec(e, &e->x);
    if ((!e->n)) goto UpdateLoop;
    goto Return; // then leave

//------------------------------------------------------------------------

MoveEnemyHorizontally:
    smb_inc(e, &e->x); // increment offset for enemy offset
    smb_push_ret(e, 267); goto MoveObjectHorizontally; Return_267: // position object horizontally according to
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // counters, return with saved value in A,
    goto Return; // put enemy offset back in X and leave

//------------------------------------------------------------------------

MovePlayerHorizontally:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)JumpspringAnimCtrl)); // if jumpspring currently animating,
    if ((!e->z)) goto ExXMove;
    smb_set(e, &e->x, (uint8_t)e->a); // otherwise set zero for offset to use player's stuff

MoveObjectHorizontally:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_X_Speed + e->x))); // get currently saved value (horizontal
    smb_shl(e, &e->a, 1); // speed, secondary counter, whatever)
    smb_shl(e, &e->a, 1); // and move low nybble to high
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_write(e, 0x01, e->a); // store result here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_X_Speed + e->x))); // get saved value again
    smb_shr(e, &e->a, 1); // move high nybble to low
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_compare(e, e->a, 0x08); // if < 8, branch, do not change
    if ((!e->c)) goto SaveXSpd;
    smb_or(e, &e->a, (uint8_t)0b11110000); // otherwise alter high nybble

SaveXSpd: // save result here
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->y, (uint8_t)0x00); // load default Y value here
    smb_compare(e, e->a, 0x00); // if result positive, leave Y alone
    if ((!e->n)) goto UseAdder;
    smb_dec(e, &e->y); // otherwise decrement Y

UseAdder: // save Y here
    smb_write(e, 0x02, e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_X_MoveForce + e->x))); // get whatever number's here
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // add low nybble moved to high
    smb_write(e, (SprObject_X_MoveForce + e->x), e->a); // store result here
    smb_set(e, &e->a, (uint8_t)0x00); // init A
    smb_rol(e, &e->a); // rotate carry into d0
    smb_pha(e); // push onto stack
    smb_ror(e, &e->a); // rotate d0 back onto carry
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_X_Position + e->x)));
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // add carry plus saved value (high nybble moved to low
    smb_write(e, (SprObject_X_Position + e->x), e->a); // plus $f0 if necessary) to object's horizontal position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_PageLoc + e->x)));
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // add carry plus other saved value to the
    smb_write(e, (SprObject_PageLoc + e->x), e->a); // object's page location and save
    smb_pla(e);
    e->c = (uint8_t)0; // pull old carry from stack and add
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // to high nybble moved to low

ExXMove: // and leave
    goto Return;

//------------------------------------------------------------------------

MovePlayerVertically:
    smb_set(e, &e->x, (uint8_t)0x00); // set X for player offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl));
    if ((!e->z)) goto NoJSChk;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)JumpspringAnimCtrl)); // otherwise check to see if jumpspring is animating
    if ((!e->z)) goto ExXMove;

NoJSChk: // dump vertical force
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VerticalForce));
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)0x04); // set maximum vertical speed here
    goto ImposeGravitySprObj; // then jump to move player vertically

MoveD_EnemyVertically:
    smb_set(e, &e->y, (uint8_t)0x3d); // set quick movement amount downwards
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // then check enemy state
    smb_compare(e, e->a, 0x05); // if not set to unique state for spiny's egg, go ahead
    if ((!e->z)) goto ContVMove;

MoveFallingPlatform:
    smb_set(e, &e->y, (uint8_t)0x20); // set movement amount

ContVMove: // jump to skip the rest of this
    goto SetHiMax;

MoveRedPTroopaDown:
    smb_set(e, &e->y, (uint8_t)0x00); // set Y to move downwards
    goto MoveRedPTroopa; // skip to movement routine

MoveRedPTroopaUp:
    smb_set(e, &e->y, (uint8_t)0x01); // set Y to move upwards

MoveRedPTroopa:
    smb_inc(e, &e->x); // increment X for enemy offset
    smb_set(e, &e->a, (uint8_t)0x03);
    smb_write(e, 0x00, e->a); // set downward movement amount here
    smb_set(e, &e->a, (uint8_t)0x06);
    smb_write(e, 0x01, e->a); // set upward movement amount here
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, 0x02, e->a); // set maximum speed here
    smb_set(e, &e->a, (uint8_t)e->y); // set movement direction in A, and
    goto RedPTroopaGrav; // jump to move this thing

MoveDropPlatform:
    smb_set(e, &e->y, (uint8_t)0x7f); // set movement amount for drop platform
    if ((!e->z)) goto SetMdMax;

MoveEnemySlowVert:
    smb_set(e, &e->y, (uint8_t)0x0f); // set movement amount for bowser/other objects

SetMdMax: // set maximum speed in A
    smb_set(e, &e->a, (uint8_t)0x02);
    if ((!e->z)) goto SetXMoveAmt;

MoveJ_EnemyVertically:
    smb_set(e, &e->y, (uint8_t)0x1c); // set movement amount for podoboo/other objects

SetHiMax: // set maximum speed in A
    smb_set(e, &e->a, (uint8_t)0x03);

SetXMoveAmt: // set movement amount here
    smb_write(e, 0x00, e->y);
    smb_inc(e, &e->x); // increment X for enemy offset
    smb_push_ret(e, 268); goto ImposeGravitySprObj; Return_268: // do a sub to move enemy object downwards
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object buffer offset and leave
    goto Return;

//------------------------------------------------------------------------

ResidualGravityCode:
    if (0) goto ResidualGravityCode;
    smb_set(e, &e->y, (uint8_t)0x00); // this part appears to be residual,
    goto Skip_6;

ImposeGravityBlock:
    smb_set(e, &e->y, (uint8_t)0x01); // set offset for maximum speed
Skip_6:
    smb_set(e, &e->a, (uint8_t)0x50); // set movement amount here
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MaxSpdBlockData + e->y))); // get maximum speed

ImposeGravitySprObj:
    smb_write(e, 0x02, e->a); // set maximum speed here
    smb_set(e, &e->a, (uint8_t)0x00); // set value to move downwards
    goto ImposeGravity; // jump to the code that actually moves it

MovePlatformDown:
    smb_set(e, &e->a, (uint8_t)0x00); // save value to stack (if branching here, execute next
    goto Skip_7;

MovePlatformUp:
    smb_set(e, &e->a, (uint8_t)0x01); // save value to stack
Skip_7:
    smb_pha(e);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // get enemy object identifier
    smb_inc(e, &e->x); // increment offset for enemy object
    smb_set(e, &e->a, (uint8_t)0x05); // load default value here
    smb_compare(e, e->y, 0x29); // residual comparison, object #29 never executes
    if ((!e->z)) goto SetDplSpd;
    smb_set(e, &e->a, (uint8_t)0x09); // residual code

SetDplSpd: // save downward movement amount here
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)0x0a); // save upward movement amount here
    smb_write(e, 0x01, e->a);
    smb_set(e, &e->a, (uint8_t)0x03); // save maximum vertical speed here
    smb_write(e, 0x02, e->a);
    smb_pla(e); // get value from stack
    smb_set(e, &e->y, (uint8_t)e->a); // use as Y, then move onto code shared by red koopa

RedPTroopaGrav:
    smb_push_ret(e, 269); goto ImposeGravity; Return_269: // do a sub to move object gradually
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object offset and leave
    goto Return;

//------------------------------------------------------------------------

ImposeGravity:
    smb_pha(e); // push value to stack
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_YMF_Dummy + e->x)));
    e->c = (uint8_t)0; // add value in movement force to contents of dummy variable
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_MoveForce + e->x)));
    smb_write(e, (SprObject_YMF_Dummy + e->x), e->a);
    smb_set(e, &e->y, (uint8_t)0x00); // set Y to zero by default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_Speed + e->x))); // get current vertical speed
    if ((!e->n)) goto AlterYP;
    smb_dec(e, &e->y); // otherwise decrement Y

AlterYP: // store Y here
    smb_write(e, 0x07, e->y);
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_Position + e->x))); // add vertical position to vertical speed plus carry
    smb_write(e, (SprObject_Y_Position + e->x), e->a); // store as new vertical position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_HighPos + e->x)));
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x07)); // add carry plus contents of $07 to vertical high byte
    smb_write(e, (SprObject_Y_HighPos + e->x), e->a); // store as new vertical high byte
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_MoveForce + e->x)));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // add downward movement amount to contents of $0433
    smb_write(e, (SprObject_Y_MoveForce + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_Speed + e->x))); // add carry to vertical speed and store
    smb_add(e, &e->a, (uint8_t)0x00);
    smb_write(e, (SprObject_Y_Speed + e->x), e->a);
    smb_compare(e, e->a, smb_read(e, (uint16_t)0x02)); // compare to maximum speed
    if (e->n) goto ChkUpM;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_MoveForce + e->x)));
    smb_compare(e, e->a, 0x80); // if less positively than preset maximum, skip this part
    if ((!e->c)) goto ChkUpM;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02));
    smb_write(e, (SprObject_Y_Speed + e->x), e->a); // keep vertical speed within maximum value
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (SprObject_Y_MoveForce + e->x), e->a); // clear fractional

ChkUpM: // get value from stack
    smb_pla(e);
    if (e->z) goto ExVMove;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02));
    smb_xor(e, &e->a, (uint8_t)0b11111111); // otherwise get two's compliment of maximum speed
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_inc(e, &e->y);
    smb_write(e, 0x07, e->y); // store two's compliment here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_MoveForce + e->x)));
    e->c = (uint8_t)1; // subtract upward movement amount from contents
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // of movement force, note that $01 is twice as large as $00,
    smb_write(e, (SprObject_Y_MoveForce + e->x), e->a); // thus it effectively undoes add we did earlier
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_Speed + e->x)));
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow from vertical speed and store
    smb_write(e, (SprObject_Y_Speed + e->x), e->a);
    smb_compare(e, e->a, smb_read(e, (uint16_t)0x07)); // compare vertical speed to two's compliment
    if ((!e->n)) goto ExVMove;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_MoveForce + e->x)));
    smb_compare(e, e->a, 0x80); // check if fractional part is above certain amount,
    if (e->c) goto ExVMove;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x07));
    smb_write(e, (SprObject_Y_Speed + e->x), e->a); // keep vertical speed within maximum value
    smb_set(e, &e->a, (uint8_t)0xff);
    smb_write(e, (SprObject_Y_MoveForce + e->x), e->a); // clear fractional

ExVMove: // leave!
    goto Return;

//------------------------------------------------------------------------

EnemiesAndLoopsCore:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->x))); // check data here for MSB set
    smb_pha(e); // save in stack
    smb_shl(e, &e->a, 1);
    if (e->c) goto ChkBowserF;
    smb_pla(e); // get from stack
    if (e->z) goto ChkAreaTsk;
    goto RunEnemyObjectsCore; // otherwise, jump to run enemy subroutines

ChkAreaTsk: // check number of tasks to perform
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaParserTaskNum));
    smb_and(e, &e->a, (uint8_t)0x07);
    smb_compare(e, e->a, 0x07); // if at a specific task, jump and leave
    if (e->z) goto ExitELCore;
    goto ProcLoopCommand; // otherwise, jump to process loop command/load enemies

ChkBowserF: // get data from stack
    smb_pla(e);
    smb_and(e, &e->a, (uint8_t)0b00001111); // mask out high nybble
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->y))); // use as pointer and load same place with different offset
    if ((!e->z)) goto ExitELCore;
    smb_write(e, (Enemy_Flag + e->x), e->a); // if second enemy flag not set, also clear first one

ExitELCore:
    goto Return;

//------------------------------------------------------------------------

ExecGameLoopback:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc)); // send player back four pages
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x04);
    smb_write(e, Player_PageLoc, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPageLoc)); // send current page back four pages
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x04);
    smb_write(e, CurrentPageLoc, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_PageLoc)); // subtract four from page location
    e->c = (uint8_t)1; // of screen's left border
    smb_sub(e, &e->a, (uint8_t)0x04);
    smb_write(e, ScreenLeft_PageLoc, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenRight_PageLoc)); // do the same for the page location
    e->c = (uint8_t)1; // of screen's right border
    smb_sub(e, &e->a, (uint8_t)0x04);
    smb_write(e, ScreenRight_PageLoc, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaObjectPageLoc)); // subtract four from page control
    e->c = (uint8_t)1; // for area objects
    smb_sub(e, &e->a, (uint8_t)0x04);
    smb_write(e, AreaObjectPageLoc, e->a);
    smb_set(e, &e->a, (uint8_t)0x00); // initialize page select for both
    smb_write(e, EnemyObjectPageSel, e->a); // area and enemy objects
    smb_write(e, AreaObjectPageSel, e->a);
    smb_write(e, EnemyDataOffset, e->a); // initialize enemy object data offset
    smb_write(e, EnemyObjectPageLoc, e->a); // and enemy object page control
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaDataOfsLoopback + e->y))); // adjust area object offset based on
    smb_write(e, AreaDataOffset, e->a); // which loop command we encountered
    goto Return;

//------------------------------------------------------------------------

ProcLoopCommand:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)LoopCommand)); // check if loop command was found
    if (e->z) goto ChkEnemyFrenzy;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentColumnPos)); // check to see if we're still on the first page
    if ((!e->z)) goto ChkEnemyFrenzy;
    smb_set(e, &e->y, (uint8_t)0x0b); // start at the end of each set of loop data

FindLoop:
    smb_dec(e, &e->y);
    if (e->n) goto ChkEnemyFrenzy;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // check to see if one of the world numbers
    smb_compare(e, e->a, smb_read(e, (uint16_t)(LoopCmdWorldNumber + e->y))); // matches our current world number
    if ((!e->z)) goto FindLoop;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPageLoc)); // check to see if one of the page numbers
    smb_compare(e, e->a, smb_read(e, (uint16_t)(LoopCmdPageNumber + e->y))); // matches the page we're currently on
    if ((!e->z)) goto FindLoop;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // check to see if the player is at the correct position
    smb_compare(e, e->a, smb_read(e, (uint16_t)(LoopCmdYPosition + e->y))); // if not, branch to check for world 7
    if ((!e->z)) goto WrongChk;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_State)); // check to see if the player is
    smb_compare(e, e->a, 0x00); // on solid ground (i.e. not jumping or falling)
    if ((!e->z)) goto WrongChk;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // are we in world 7? (check performed on correct
    smb_compare(e, e->a, World7); // vertical position and on solid ground)
    if ((!e->z)) goto InitMLp;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)MultiLoopCorrectCntr, &tmp); smb_inc(e, p_tmp); } // increment counter for correct progression

IncMLoop: // increment master multi-part counter
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)MultiLoopPassCntr, &tmp); smb_inc(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)MultiLoopPassCntr)); // have we done all three parts?
    smb_compare(e, e->a, 0x03);
    if ((!e->z)) goto InitLCmd;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)MultiLoopCorrectCntr)); // if so, have we done them all correctly?
    smb_compare(e, e->a, 0x03);
    if (e->z) goto InitMLp;
    if ((!e->z)) goto DoLpBack;

WrongChk: // are we in world 7? (check performed on
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber));
    smb_compare(e, e->a, World7); // incorrect vertical position or not on solid ground)
    if (e->z) goto IncMLoop;

DoLpBack: // if player is not in right place, loop back
    smb_push_ret(e, 270); goto ExecGameLoopback; Return_270:
    smb_push_ret(e, 271); goto KillAllEnemies; Return_271:

InitMLp: // initialize counters used for multi-part loop commands
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, MultiLoopPassCntr, e->a);
    smb_write(e, MultiLoopCorrectCntr, e->a);

InitLCmd: // initialize loop command flag
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, LoopCommand, e->a);

ChkEnemyFrenzy:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EnemyFrenzyQueue)); // check for enemy object in frenzy queue
    if (e->z) goto ProcessEnemyData;
    smb_write(e, (Enemy_ID + e->x), e->a); // store as enemy object identifier here
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_Flag + e->x), e->a); // activate enemy object flag
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (Enemy_State + e->x), e->a); // initialize state and frenzy queue
    smb_write(e, EnemyFrenzyQueue, e->a);
    goto InitEnemyObject; // and then jump to deal with this enemy

ProcessEnemyData:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)EnemyDataOffset)); // get offset of enemy object data
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y))); // load first byte
    smb_compare(e, e->a, 0xff); // check for EOD terminator
    if ((!e->z)) goto CheckEndofBuffer;
    goto CheckFrenzyBuffer; // if found, jump to check frenzy buffer, otherwise

CheckEndofBuffer:
    smb_and(e, &e->a, (uint8_t)0b00001111); // check for special row $0e
    smb_compare(e, e->a, 0x0e);
    if (e->z) goto CheckRightBounds;
    smb_compare(e, e->x, 0x05); // check for end of buffer
    if ((!e->c)) goto CheckRightBounds;
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y))); // check for specific value here
    smb_and(e, &e->a, (uint8_t)0b00111111); // not sure what this was intended for, exactly
    smb_compare(e, e->a, 0x2e); // this part is quite possibly residual code
    if (e->z) goto CheckRightBounds;
    goto Return; // the sixth slot

//------------------------------------------------------------------------

CheckRightBounds:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenRight_X_Pos)); // add 48 to pixel coordinate of right boundary
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x30);
    smb_and(e, &e->a, (uint8_t)0b11110000); // store high nybble
    smb_write(e, 0x07, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenRight_PageLoc)); // add carry to page location of right boundary
    smb_add(e, &e->a, (uint8_t)0x00);
    smb_write(e, 0x06, e->a); // store page location + carry
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)EnemyDataOffset));
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y))); // if MSB of enemy object is clear, branch to check for row $0f
    smb_shl(e, &e->a, 1);
    if ((!e->c)) goto CheckPageCtrlRow;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EnemyObjectPageSel)); // if page select already set, do not set again
    if ((!e->z)) goto CheckPageCtrlRow;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)EnemyObjectPageSel, &tmp); smb_inc(e, p_tmp); } // otherwise, if MSB is set, set page select
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)EnemyObjectPageLoc, &tmp); smb_inc(e, p_tmp); } // and increment page control

CheckPageCtrlRow:
    smb_dec(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y))); // reread first byte
    smb_and(e, &e->a, (uint8_t)0x0f);
    smb_compare(e, e->a, 0x0f); // check for special row $0f
    if ((!e->z)) goto PositionEnemyObj;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EnemyObjectPageSel)); // if page select set,
    if ((!e->z)) goto PositionEnemyObj;
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y))); // otherwise, get second byte, mask out 2 MSB
    smb_and(e, &e->a, (uint8_t)0b00111111);
    smb_write(e, EnemyObjectPageLoc, e->a); // store as page control for enemy object data
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)EnemyDataOffset, &tmp); smb_inc(e, p_tmp); } // increment enemy object data offset 2 bytes
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)EnemyDataOffset, &tmp); smb_inc(e, p_tmp); }
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)EnemyObjectPageSel, &tmp); smb_inc(e, p_tmp); } // set page select for enemy object data and
    goto ProcLoopCommand; // jump back to process loop commands again

PositionEnemyObj:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EnemyObjectPageLoc)); // store page control as page location
    smb_write(e, (Enemy_PageLoc + e->x), e->a); // for enemy object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y))); // get first byte of enemy object
    smb_and(e, &e->a, (uint8_t)0b11110000);
    smb_write(e, (Enemy_X_Position + e->x), e->a); // store column position
    smb_compare(e, e->a, smb_read(e, (uint16_t)ScreenRight_X_Pos)); // check column position against right boundary
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->x))); // without subtracting, then subtract borrow
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenRight_PageLoc)); // from page location
    if (e->c) goto CheckRightExtBounds;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y)));
    smb_and(e, &e->a, (uint8_t)0b00001111); // check for special row $0e
    smb_compare(e, e->a, 0x0e); // if found, jump elsewhere
    if (e->z) goto ParseRow0e;
    goto CheckThreeBytes; // if not found, unconditional jump

CheckRightExtBounds:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x07)); // check right boundary + 48 against
    smb_compare(e, e->a, smb_read(e, (uint16_t)(Enemy_X_Position + e->x))); // column position without subtracting,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x06)); // then subtract borrow from page control temp
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->x))); // plus carry
    if ((!e->c)) goto CheckFrenzyBuffer;
    smb_set(e, &e->a, (uint8_t)0x01); // store value in vertical high byte
    smb_write(e, (Enemy_Y_HighPos + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y))); // get first byte again
    smb_shl(e, &e->a, 1); // multiply by four to get the vertical
    smb_shl(e, &e->a, 1); // coordinate
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_write(e, (Enemy_Y_Position + e->x), e->a);
    smb_compare(e, e->a, 0xe0); // do one last check for special row $0e
    if (e->z) goto ParseRow0e;
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y))); // get second byte of object
    smb_and(e, &e->a, (uint8_t)0b01000000); // check to see if hard mode bit is set
    if (e->z) goto CheckForEnemyGroup;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode)); // if set, check to see if secondary hard mode flag
    if (e->z) goto Inc2B;

CheckForEnemyGroup:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y))); // get second byte and mask out 2 MSB
    smb_and(e, &e->a, (uint8_t)0b00111111);
    smb_compare(e, e->a, 0x37); // check for value below $37
    if ((!e->c)) goto BuzzyBeetleMutate;
    smb_compare(e, e->a, 0x3f); // if $37 or greater, check for value
    if ((!e->c)) goto DoGroup;

BuzzyBeetleMutate:
    smb_compare(e, e->a, Goomba); // if below $37, check for goomba
    if ((!e->z)) goto StrID;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)PrimaryHardMode)); // check if primary hard mode flag is set
    if (e->z) goto StrID;
    smb_set(e, &e->a, (uint8_t)BuzzyBeetle);

StrID: // store enemy object number into buffer
    smb_write(e, (Enemy_ID + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_Flag + e->x), e->a); // set flag for enemy in buffer
    smb_push_ret(e, 272); goto InitEnemyObject; Return_272:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->x))); // check to see if flag is set
    if ((!e->z)) goto Inc2B;
    goto Return;

//------------------------------------------------------------------------

CheckFrenzyBuffer:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EnemyFrenzyBuffer)); // if enemy object stored in frenzy buffer
    if ((!e->z)) goto StrFre;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VineFlagOffset)); // otherwise check vine flag offset
    smb_compare(e, e->a, 0x01);
    if ((!e->z)) goto ExEPar;
    smb_set(e, &e->a, (uint8_t)VineObject); // otherwise put vine in enemy identifier

StrFre: // store contents of frenzy buffer into enemy identifier value
    smb_write(e, (Enemy_ID + e->x), e->a);

InitEnemyObject:
    smb_set(e, &e->a, (uint8_t)0x00); // initialize enemy state
    smb_write(e, (Enemy_State + e->x), e->a);
    smb_push_ret(e, 273); goto CheckpointEnemyID; Return_273: // jump ahead to run jump engine and subroutines

ExEPar: // then leave
    goto Return;

//------------------------------------------------------------------------

DoGroup:
    goto HandleGroupEnemies; // handle enemy group objects

ParseRow0e:
    smb_inc(e, &e->y); // increment Y to load third byte of object
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y)));
    smb_shr(e, &e->a, 1); // move 3 MSB to the bottom, effectively
    smb_shr(e, &e->a, 1); // making %xxx00000 into %00000xxx
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_compare(e, e->a, smb_read(e, (uint16_t)WorldNumber)); // is it the same world number as we're on?
    if ((!e->z)) goto NotUse;
    smb_dec(e, &e->y); // of the same area, like the underground bonus areas)
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y))); // otherwise, get second byte and use as offset
    smb_write(e, AreaPointer, e->a); // to addresses for level and enemy object data
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y))); // get third byte again, and this time mask out
    smb_and(e, &e->a, (uint8_t)0b00011111); // the 3 MSB from before, save as page number to be
    smb_write(e, EntrancePage, e->a); // used upon entry to area, if area is entered

NotUse:
    goto Inc3B;

CheckThreeBytes:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)EnemyDataOffset)); // load current offset for enemy object data
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)EnemyData) + e->y))); // get first byte
    smb_and(e, &e->a, (uint8_t)0b00001111); // check for special row $0e
    smb_compare(e, e->a, 0x0e);
    if ((!e->z)) goto Inc2B;

Inc3B: // if row = $0e, increment three bytes
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)EnemyDataOffset, &tmp); smb_inc(e, p_tmp); }

Inc2B: // otherwise increment two bytes
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)EnemyDataOffset, &tmp); smb_inc(e, p_tmp); }
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)EnemyDataOffset, &tmp); smb_inc(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)0x00); // init page select for enemy objects
    smb_write(e, EnemyObjectPageSel, e->a);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // reload current offset in enemy buffers
    goto Return; // and leave

//------------------------------------------------------------------------

CheckpointEnemyID:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, 0x15); // check enemy object identifier for $15 or greater
    if (e->c) goto InitEnemyRoutines;
    smb_set(e, &e->y, (uint8_t)e->a); // save identifier in Y register for now
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    smb_add(e, &e->a, (uint8_t)0x08); // add eight pixels to what will eventually be the
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // enemy object's vertical coordinate ($00-$14 only)
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (EnemyOffscrBitsMasked + e->x), e->a); // set offscreen masked bit
    smb_set(e, &e->a, (uint8_t)e->y); // get identifier back and use as offset for jump engine

InitEnemyRoutines:
    switch (e->a)
    {
    case 0:
        goto InitNormalEnemy; // for objects $00-$0f
    case 1:
        goto InitNormalEnemy;
    case 2:
        goto InitNormalEnemy;
    case 3:
        goto InitRedKoopa;
    case 4:
        goto NoInitCode;
    case 5:
        goto InitHammerBro;
    case 6:
        goto InitGoomba;
    case 7:
        goto InitBloober;
    case 8:
        goto InitBulletBill;
    case 9:
        goto NoInitCode;
    case 10:
        goto InitCheepCheep;
    case 11:
        goto InitCheepCheep;
    case 12:
        goto InitPodoboo;
    case 13:
        goto InitPiranhaPlant;
    case 14:
        goto InitJumpGPTroopa;
    case 15:
        goto InitRedPTroopa;
    case 16:
        goto InitHorizFlySwimEnemy; // for objects $10-$1f
    case 17:
        goto InitLakitu;
    case 18:
        goto InitEnemyFrenzy;
    case 19:
        goto NoInitCode;
    case 20:
        goto InitEnemyFrenzy;
    case 21:
        goto InitEnemyFrenzy;
    case 22:
        goto InitEnemyFrenzy;
    case 23:
        goto InitEnemyFrenzy;
    case 24:
        goto EndFrenzy;
    case 25:
        goto NoInitCode;
    case 26:
        goto NoInitCode;
    case 27:
        goto InitShortFirebar;
    case 28:
        goto InitShortFirebar;
    case 29:
        goto InitShortFirebar;
    case 30:
        goto InitShortFirebar;
    case 31:
        goto InitLongFirebar;
    case 32:
        goto NoInitCode; // for objects $20-$2f
    case 33:
        goto NoInitCode;
    case 34:
        goto NoInitCode;
    case 35:
        goto NoInitCode;
    case 36:
        goto InitBalPlatform;
    case 37:
        goto InitVertPlatform;
    case 38:
        goto LargeLiftUp;
    case 39:
        goto LargeLiftDown;
    case 40:
        goto InitHoriPlatform;
    case 41:
        goto InitDropPlatform;
    case 42:
        goto InitHoriPlatform;
    case 43:
        goto PlatLiftUp;
    case 44:
        goto PlatLiftDown;
    case 45:
        goto InitBowser;
    case 46:
        goto PwrUpJmp; // possibly dummy value
    case 47:
        goto Setup_Vine;
    case 48:
        goto NoInitCode; // for objects $30-$36
    case 49:
        goto NoInitCode;
    case 50:
        goto NoInitCode;
    case 51:
        goto NoInitCode;
    case 52:
        goto NoInitCode;
    case 53:
        goto InitRetainerObj;
    case 54:
        goto EndOfEnemyInitCode;
    }

NoInitCode:
    goto Return; // this executed when enemy object has no init code

//------------------------------------------------------------------------

InitGoomba:
    smb_push_ret(e, 274); goto InitNormalEnemy; Return_274: // set appropriate horizontal speed
    goto SmallBBox; // set $09 as bounding box control, set other values

InitPodoboo:
    smb_set(e, &e->a, (uint8_t)0x02); // set enemy position to below
    smb_write(e, (Enemy_Y_HighPos + e->x), e->a); // the bottom of the screen
    smb_write(e, (Enemy_Y_Position + e->x), e->a);
    smb_shr(e, &e->a, 1);
    smb_write(e, (EnemyIntervalTimer + e->x), e->a); // set timer for enemy
    smb_shr(e, &e->a, 1);
    smb_write(e, (Enemy_State + e->x), e->a); // initialize enemy state, then jump to use
    goto SmallBBox; // $09 as bounding box size and set other things

InitRetainerObj:
    smb_set(e, &e->a, (uint8_t)0xb8); // set fixed vertical position for
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // princess/mushroom retainer object
    goto Return;

//------------------------------------------------------------------------

InitNormalEnemy:
    smb_set(e, &e->y, (uint8_t)0x01); // load offset of 1 by default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PrimaryHardMode)); // check for primary hard mode flag set
    if ((!e->z)) goto GetESpd;
    smb_dec(e, &e->y); // if not set, decrement offset

GetESpd: // get appropriate horizontal speed
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(NormalXSpdData + e->y)));

SetESpd: // store as speed for enemy object
    smb_write(e, (Enemy_X_Speed + e->x), e->a);
    goto TallBBox; // branch to set bounding box control and other data

InitRedKoopa:
    smb_push_ret(e, 275); goto InitNormalEnemy; Return_275: // load appropriate horizontal speed
    smb_set(e, &e->a, (uint8_t)0x01); // set enemy state for red koopa troopa $03
    smb_write(e, (Enemy_State + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

InitHammerBro:
    smb_set(e, &e->a, (uint8_t)0x00); // init horizontal speed and timer used by hammer bro
    smb_write(e, (HammerThrowingTimer + e->x), e->a); // apparently to time hammer throwing
    smb_write(e, (Enemy_X_Speed + e->x), e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode)); // get secondary hard mode flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(HBroWalkingTimerData + e->y)));
    smb_write(e, (EnemyIntervalTimer + e->x), e->a); // set value as delay for hammer bro to walk left
    smb_set(e, &e->a, (uint8_t)0x0b); // set specific value for bounding box size control
    goto SetBBox;

InitHorizFlySwimEnemy:
    smb_set(e, &e->a, (uint8_t)0x00); // initialize horizontal speed
    goto SetESpd;

InitBloober:
    smb_set(e, &e->a, (uint8_t)0x00); // initialize horizontal speed
    smb_write(e, (BlooperMoveSpeed + e->x), e->a);

SmallBBox: // set specific bounding box size control
    smb_set(e, &e->a, (uint8_t)0x09);
    if ((!e->z)) goto SetBBox;

InitRedPTroopa:
    smb_set(e, &e->y, (uint8_t)0x30); // load central position adder for 48 pixels down
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // set vertical coordinate into location to
    smb_write(e, (RedPTroopaOrigXPos + e->x), e->a); // be used as original vertical coordinate
    if ((!e->n)) goto GetCent;
    smb_set(e, &e->y, (uint8_t)0xe0); // if => $80, load position adder for 32 pixels up

GetCent: // send central position adder to A
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // add to current vertical coordinate
    smb_write(e, (RedPTroopaCenterYPos + e->x), e->a); // store as central vertical coordinate

TallBBox: // set specific bounding box size control
    smb_set(e, &e->a, (uint8_t)0x03);

SetBBox: // set bounding box control here
    smb_write(e, (Enemy_BoundBoxCtrl + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x02); // set moving direction for left
    smb_write(e, (Enemy_MovingDir + e->x), e->a);

InitVStf: // initialize vertical speed
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (Enemy_Y_Speed + e->x), e->a); // and movement force
    smb_write(e, (Enemy_Y_MoveForce + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

InitBulletBill:
    smb_set(e, &e->a, (uint8_t)0x02); // set moving direction for left
    smb_write(e, (Enemy_MovingDir + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x09); // set bounding box control for $09
    smb_write(e, (Enemy_BoundBoxCtrl + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

InitCheepCheep:
    smb_push_ret(e, 276); goto SmallBBox; Return_276: // set vertical bounding box, speed, init others
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PseudoRandomBitReg + e->x))); // check one portion of LSFR
    smb_and(e, &e->a, (uint8_t)0b00010000); // get d4 from it
    smb_write(e, (CheepCheepMoveMFlag + e->x), e->a); // save as movement flag of some sort
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    smb_write(e, (CheepCheepOrigYPos + e->x), e->a); // save original vertical coordinate here
    goto Return;

//------------------------------------------------------------------------

InitLakitu:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EnemyFrenzyBuffer)); // check to see if an enemy is already in
    if ((!e->z)) goto KillLakitu;

SetupLakitu:
    smb_set(e, &e->a, (uint8_t)0x00); // erase counter for lakitu's reappearance
    smb_write(e, LakituReappearTimer, e->a);
    smb_push_ret(e, 277); goto InitHorizFlySwimEnemy; Return_277: // set $03 as bounding box, set other attributes
    goto TallBBox2; // set $03 as bounding box again (not necessary) and leave

KillLakitu:
    goto EraseEnemyObject;

LakituAndSpinyHandler:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrenzyEnemyTimer)); // if timer here not expired, leave
    if ((!e->z)) goto ExLSHand;
    smb_compare(e, e->x, 0x05); // if we are on the special use slot, leave
    if (e->c) goto ExLSHand;
    smb_set(e, &e->a, (uint8_t)0x80); // set timer
    smb_write(e, FrenzyEnemyTimer, e->a);
    smb_set(e, &e->y, (uint8_t)0x04); // start with the last enemy slot

ChkLak: // check all enemy slots to see
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->y)));
    smb_compare(e, e->a, Lakitu); // if lakitu is on one of them
    if (e->z) goto CreateSpiny;
    smb_dec(e, &e->y); // otherwise check another slot
    if ((!e->n)) goto ChkLak;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)LakituReappearTimer, &tmp); smb_inc(e, p_tmp); } // increment reappearance timer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)LakituReappearTimer));
    smb_compare(e, e->a, 0x07); // check to see if we're up to a certain value yet
    if ((!e->c)) goto ExLSHand;
    smb_set(e, &e->x, (uint8_t)0x04); // start with the last enemy slot again

ChkNoEn: // check enemy buffer flag for non-active enemy slot
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->x)));
    if (e->z) goto CreateL;
    smb_dec(e, &e->x); // otherwise check next slot
    if ((!e->n)) goto ChkNoEn;
    if (e->n) goto RetEOfs;

CreateL: // initialize enemy state
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (Enemy_State + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)Lakitu); // create lakitu enemy object
    smb_write(e, (Enemy_ID + e->x), e->a);
    smb_push_ret(e, 278); goto SetupLakitu; Return_278: // do a sub to set up lakitu
    smb_set(e, &e->a, (uint8_t)0x20);
    smb_push_ret(e, 279); goto PutAtRightExtent; Return_279: // finish setting up lakitu

RetEOfs: // get enemy object buffer offset again and leave
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));

ExLSHand:
    goto Return;

//------------------------------------------------------------------------

CreateSpiny:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // if player above a certain point, branch to leave
    smb_compare(e, e->a, 0x2c);
    if ((!e->c)) goto ExLSHand;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->y))); // if lakitu is not in normal state, branch to leave
    if ((!e->z)) goto ExLSHand;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->y))); // store horizontal coordinates (high and low) of lakitu
    smb_write(e, (Enemy_PageLoc + e->x), e->a); // into the coordinates of the spiny we're going to create
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->y)));
    smb_write(e, (Enemy_X_Position + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x01); // put spiny within vertical screen unit
    smb_write(e, (Enemy_Y_HighPos + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->y))); // put spiny eight pixels above where lakitu is
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x08);
    smb_write(e, (Enemy_Y_Position + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PseudoRandomBitReg + e->x))); // get 2 LSB of LSFR and save to Y
    smb_and(e, &e->a, (uint8_t)0b00000011);
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->x, (uint8_t)0x02);

DifLoop: // get three values and save them
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PRDiffAdjustData + e->y)));
    smb_write(e, (0x01 + e->x), e->a); // to $01-$03
    smb_inc(e, &e->y);
    smb_inc(e, &e->y); // increment Y four bytes for each value
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_dec(e, &e->x); // decrement X for each one
    if ((!e->n)) goto DifLoop;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object buffer offset
    smb_push_ret(e, 280); goto PlayerLakituDiff; Return_280: // move enemy, change direction, get value - difference
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_X_Speed)); // check player's horizontal speed
    smb_compare(e, e->y, 0x08);
    if (e->c) goto SetSpSpd;
    smb_set(e, &e->y, (uint8_t)e->a); // otherwise save value in A to Y for now
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PseudoRandomBitReg + 1) + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00000011); // get one of the LSFR parts and save the 2 LSB
    if (e->z) goto UsePosv;
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_xor(e, &e->a, (uint8_t)0b11111111); // otherwise get two's compliment of Y
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_inc(e, &e->y);

UsePosv: // put value from A in Y back to A (they will be lost anyway)
    smb_set(e, &e->a, (uint8_t)e->y);

SetSpSpd: // set bounding box control, init attributes, lose contents of A
    smb_push_ret(e, 281); goto SmallBBox; Return_281:
    smb_set(e, &e->y, (uint8_t)0x02);
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // set horizontal speed to zero because previous contents
    smb_compare(e, e->a, 0x00); // of A were lost...branch here will never be taken for
    if (e->n) goto SpinyRte;
    smb_dec(e, &e->y);

SpinyRte: // set moving direction to the right
    smb_write(e, (Enemy_MovingDir + e->x), e->y);
    smb_set(e, &e->a, (uint8_t)0xfd);
    smb_write(e, (Enemy_Y_Speed + e->x), e->a); // set vertical speed to move upwards
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_Flag + e->x), e->a); // enable enemy object by setting flag
    smb_set(e, &e->a, (uint8_t)0x05);
    smb_write(e, (Enemy_State + e->x), e->a); // put spiny in egg state and leave

ChpChpEx:
    goto Return;

//------------------------------------------------------------------------

InitLongFirebar:
    smb_push_ret(e, 282); goto DuplicateEnemyObj; Return_282: // create enemy object for long firebar

InitShortFirebar:
    smb_set(e, &e->a, (uint8_t)0x00); // initialize low byte of spin state
    smb_write(e, (FirebarSpinState_Low + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // subtract $1b from enemy identifier
    e->c = (uint8_t)1; // to get proper offset for firebar data
    smb_sub(e, &e->a, (uint8_t)0x1b);
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarSpinSpdData + e->y))); // get spinning speed of firebar
    smb_write(e, (FirebarSpinSpeed + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarSpinDirData + e->y))); // get spinning direction of firebar
    smb_write(e, (FirebarSpinDirection + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    e->c = (uint8_t)0; // add four pixels to vertical coordinate
    smb_add(e, &e->a, (uint8_t)0x04);
    smb_write(e, (Enemy_Y_Position + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x)));
    e->c = (uint8_t)0; // add four pixels to horizontal coordinate
    smb_add(e, &e->a, (uint8_t)0x04);
    smb_write(e, (Enemy_X_Position + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->x)));
    smb_add(e, &e->a, (uint8_t)0x00); // add carry to page location
    smb_write(e, (Enemy_PageLoc + e->x), e->a);
    goto TallBBox2; // set bounding box control (not used) and leave

InitFlyingCheepCheep:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrenzyEnemyTimer)); // if timer here not expired yet, branch to leave
    if ((!e->z)) goto ChpChpEx;
    smb_push_ret(e, 283); goto SmallBBox; Return_283: // jump to set bounding box size $09 and init other values
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PseudoRandomBitReg + 1) + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00000011); // set pseudorandom offset here
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FlyCCTimerData + e->y))); // load timer with pseudorandom offset
    smb_write(e, FrenzyEnemyTimer, e->a);
    smb_set(e, &e->y, (uint8_t)0x03); // load Y with default value
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode));
    if (e->z) goto MaxCC;
    smb_inc(e, &e->y); // otherwise, increment Y to allow as many as four onscreen

MaxCC: // store whatever pseudorandom bits are in Y
    smb_write(e, 0x00, e->y);
    smb_compare(e, e->x, smb_read(e, (uint16_t)0x00)); // compare enemy object buffer offset with Y
    if (e->c) goto ChpChpEx;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PseudoRandomBitReg + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00000011); // get last two bits of LSFR, first part
    smb_write(e, 0x00, e->a); // and store in two places
    smb_write(e, 0x01, e->a);
    smb_set(e, &e->a, (uint8_t)0xfb); // set vertical speed for cheep-cheep
    smb_write(e, (Enemy_Y_Speed + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x00); // load default value
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_X_Speed)); // check player's horizontal speed
    if (e->z) goto GSeed;
    smb_set(e, &e->a, (uint8_t)0x04);
    smb_compare(e, e->y, 0x19); // if moving to the right but not very quickly,
    if ((!e->c)) goto GSeed;
    smb_shl(e, &e->a, 1); // otherwise, multiply A by 2

GSeed: // save to stack
    smb_pha(e);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // add to last two bits of LSFR we saved earlier
    smb_write(e, 0x00, e->a); // save it there
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PseudoRandomBitReg + 1) + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00000011); // if neither of the last two bits of second LSFR set,
    if (e->z) goto RSeed;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PseudoRandomBitReg + 2) + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00001111); // otherwise overwrite with lower nybble of
    smb_write(e, 0x00, e->a); // third LSFR part

RSeed: // get value from stack we saved earlier
    smb_pla(e);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // add to last two bits of LSFR we saved in other place
    smb_set(e, &e->y, (uint8_t)e->a); // use as pseudorandom offset here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FlyCCXSpeedData + e->y))); // get horizontal speed using pseudorandom offset
    smb_write(e, (Enemy_X_Speed + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x01); // set to move towards the right
    smb_write(e, (Enemy_MovingDir + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Speed)); // if player moving left or right, branch ahead of this part
    if ((!e->z)) goto D2XPos1;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x00)); // get first LSFR or third LSFR lower nybble
    smb_set(e, &e->a, (uint8_t)e->y); // and check for d1 set
    smb_and(e, &e->a, (uint8_t)0b00000010);
    if (e->z) goto D2XPos1;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Speed + e->x)));
    smb_xor(e, &e->a, (uint8_t)0xff); // if d1 set, change horizontal speed
    e->c = (uint8_t)0; // into two's compliment, thus moving in the opposite
    smb_add(e, &e->a, (uint8_t)0x01); // direction
    smb_write(e, (Enemy_X_Speed + e->x), e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_MovingDir + e->x), &tmp); smb_inc(e, p_tmp); } // increment to move towards the left

D2XPos1: // get first LSFR or third LSFR lower nybble again
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_and(e, &e->a, (uint8_t)0b00000010);
    if (e->z) goto D2XPos2;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // get player's horizontal position
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FlyCCXPositionData + e->y))); // if d1 set, add value obtained from pseudorandom offset
    smb_write(e, (Enemy_X_Position + e->x), e->a); // and save as enemy's horizontal position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc)); // get player's page location
    smb_add(e, &e->a, (uint8_t)0x00); // add carry and jump past this part
    goto FinCCSt;

D2XPos2: // get player's horizontal position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position));
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FlyCCXPositionData + e->y))); // if d1 not set, subtract value obtained from pseudorandom
    smb_write(e, (Enemy_X_Position + e->x), e->a); // offset and save as enemy's horizontal position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc)); // get player's page location
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow

FinCCSt: // save as enemy's page location
    smb_write(e, (Enemy_PageLoc + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_Flag + e->x), e->a); // set enemy's buffer flag
    smb_write(e, (Enemy_Y_HighPos + e->x), e->a); // set enemy's high vertical byte
    smb_set(e, &e->a, (uint8_t)0xf8);
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // put enemy below the screen, and we are done
    goto Return;

//------------------------------------------------------------------------

InitBowser:
    smb_push_ret(e, 284); goto DuplicateEnemyObj; Return_284: // jump to create another bowser object
    smb_write(e, BowserFront_Offset, e->x); // save offset of first here
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, BowserBodyControls, e->a); // initialize bowser's body controls
    smb_write(e, BridgeCollapseOffset, e->a); // and bridge collapse offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x)));
    smb_write(e, BowserOrigXPos, e->a); // store original horizontal position here
    smb_set(e, &e->a, (uint8_t)0xdf);
    smb_write(e, BowserFireBreathTimer, e->a); // store something here
    smb_write(e, (Enemy_MovingDir + e->x), e->a); // and in moving direction
    smb_set(e, &e->a, (uint8_t)0x20);
    smb_write(e, BowserFeetCounter, e->a); // set bowser's feet timer and in enemy timer
    smb_write(e, (EnemyFrameTimer + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x05);
    smb_write(e, BowserHitPoints, e->a); // give bowser 5 hit points
    smb_shr(e, &e->a, 1);
    smb_write(e, BowserMovementSpeed, e->a); // set default movement speed here
    goto Return;

//------------------------------------------------------------------------

DuplicateEnemyObj:
    smb_set(e, &e->y, (uint8_t)0xff); // start at beginning of enemy slots

FSLoop: // increment one slot
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->y))); // check enemy buffer flag for empty slot
    if ((!e->z)) goto FSLoop;
    smb_write(e, DuplicateObj_Offset, e->y); // otherwise set offset here
    smb_set(e, &e->a, (uint8_t)e->x); // transfer original enemy buffer offset
    smb_or(e, &e->a, (uint8_t)0b10000000); // store with d7 set as flag in new enemy
    smb_write(e, (Enemy_Flag + e->y), e->a); // slot as well as enemy offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->x)));
    smb_write(e, (Enemy_PageLoc + e->y), e->a); // copy page location and horizontal coordinates
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x))); // from original enemy to new enemy
    smb_write(e, (Enemy_X_Position + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_Flag + e->x), e->a); // set flag as normal for original enemy
    smb_write(e, (Enemy_Y_HighPos + e->y), e->a); // set high vertical byte for new enemy
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    smb_write(e, (Enemy_Y_Position + e->y), e->a); // copy vertical coordinate from original to new

FlmEx: // and then leave
    goto Return;

//------------------------------------------------------------------------

InitBowserFlame:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrenzyEnemyTimer)); // if timer not expired yet, branch to leave
    if ((!e->z)) goto FlmEx;
    smb_write(e, (Enemy_Y_MoveForce + e->x), e->a); // reset something here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)NoiseSoundQueue));
    smb_or(e, &e->a, (uint8_t)Sfx_BowserFlame); // load bowser's flame sound into queue
    smb_write(e, NoiseSoundQueue, e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)BowserFront_Offset)); // get bowser's buffer offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->y))); // check for bowser
    smb_compare(e, e->a, Bowser);
    if (e->z) goto SpawnFromMouth;
    smb_push_ret(e, 285); goto SetFlameTimer; Return_285: // get timer data based on flame counter
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x20); // add 32 frames by default
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode));
    if (e->z) goto SetFrT;
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x10); // otherwise subtract 16 frames for secondary hard mode

SetFrT: // set timer accordingly
    smb_write(e, FrenzyEnemyTimer, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PseudoRandomBitReg + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00000011); // get 2 LSB from first part of LSFR
    smb_write(e, (BowserFlamePRandomOfs + e->x), e->a); // set here
    smb_set(e, &e->y, (uint8_t)e->a); // use as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FlameYPosData + e->y))); // load vertical position based on pseudorandom offset

PutAtRightExtent:
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // set vertical position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenRight_X_Pos));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x20); // place enemy 32 pixels beyond right side of screen
    smb_write(e, (Enemy_X_Position + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenRight_PageLoc));
    smb_add(e, &e->a, (uint8_t)0x00); // add carry
    smb_write(e, (Enemy_PageLoc + e->x), e->a);
    goto FinishFlame; // skip this part to finish setting values

SpawnFromMouth:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->y))); // get bowser's horizontal position
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x0e); // subtract 14 pixels
    smb_write(e, (Enemy_X_Position + e->x), e->a); // save as flame's horizontal position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->y)));
    smb_write(e, (Enemy_PageLoc + e->x), e->a); // copy page location from bowser to flame
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->y)));
    e->c = (uint8_t)0; // add 8 pixels to bowser's vertical position
    smb_add(e, &e->a, (uint8_t)0x08);
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // save as flame's vertical position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PseudoRandomBitReg + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00000011); // get 2 LSB from first part of LSFR
    smb_write(e, (Enemy_YMF_Dummy + e->x), e->a); // save here
    smb_set(e, &e->y, (uint8_t)e->a); // use as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FlameYPosData + e->y))); // get value here using bits as offset
    smb_set(e, &e->y, (uint8_t)0x00); // load default offset
    smb_compare(e, e->a, smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // compare value to flame's current vertical position
    if ((!e->c)) goto SetMF;
    smb_inc(e, &e->y); // otherwise increment now

SetMF: // get value here and save
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FlameYMFAdderData + e->y)));
    smb_write(e, (Enemy_Y_MoveForce + e->x), e->a); // to vertical movement force
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, EnemyFrenzyBuffer, e->a); // clear enemy frenzy buffer

FinishFlame:
    smb_set(e, &e->a, (uint8_t)0x08); // set $08 for bounding box control
    smb_write(e, (Enemy_BoundBoxCtrl + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x01); // set high byte of vertical and
    smb_write(e, (Enemy_Y_HighPos + e->x), e->a); // enemy buffer flag
    smb_write(e, (Enemy_Flag + e->x), e->a);
    smb_shr(e, &e->a, 1);
    smb_write(e, (Enemy_X_MoveForce + e->x), e->a); // initialize horizontal movement force, and
    smb_write(e, (Enemy_State + e->x), e->a); // enemy state
    goto Return;

//------------------------------------------------------------------------

InitFireworks:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrenzyEnemyTimer)); // if timer not expired yet, branch to leave
    if ((!e->z)) goto ExitFWk;
    smb_set(e, &e->a, (uint8_t)0x20); // otherwise reset timer
    smb_write(e, FrenzyEnemyTimer, e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)FireworksCounter, &tmp); smb_dec(e, p_tmp); } // decrement for each explosion
    smb_set(e, &e->y, (uint8_t)0x06); // start at last slot

StarFChk:
    smb_dec(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->y))); // check for presence of star flag object
    smb_compare(e, e->a, StarFlagObject); // if there isn't a star flag object,
    if ((!e->z)) goto StarFChk;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->y)));
    e->c = (uint8_t)1; // get horizontal coordinate of star flag object, then
    smb_sub(e, &e->a, (uint8_t)0x30); // subtract 48 pixels from it and save to
    smb_pha(e); // the stack
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->y)));
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract the carry from the page location
    smb_write(e, 0x00, e->a); // of the star flag object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FireworksCounter)); // get fireworks counter
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->y))); // add state of star flag object (possibly not necessary)
    smb_set(e, &e->y, (uint8_t)e->a); // use as offset
    smb_pla(e); // get saved horizontal coordinate of star flag - 48 pixels
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FireworksXPosData + e->y))); // add number based on offset of fireworks counter
    smb_write(e, (Enemy_X_Position + e->x), e->a); // store as the fireworks object horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_add(e, &e->a, (uint8_t)0x00); // add carry and store as page location for
    smb_write(e, (Enemy_PageLoc + e->x), e->a); // the fireworks object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FireworksYPosData + e->y))); // get vertical position using same offset
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // and store as vertical coordinate for fireworks object
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_Y_HighPos + e->x), e->a); // store in vertical high byte
    smb_write(e, (Enemy_Flag + e->x), e->a); // and activate enemy buffer flag
    smb_shr(e, &e->a, 1);
    smb_write(e, (ExplosionGfxCounter + e->x), e->a); // initialize explosion counter
    smb_set(e, &e->a, (uint8_t)0x08);
    smb_write(e, (ExplosionTimerCounter + e->x), e->a); // set explosion timing counter

ExitFWk:
    goto Return;

//------------------------------------------------------------------------

BulletBillCheepCheep:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrenzyEnemyTimer)); // if timer not expired yet, branch to leave
    if ((!e->z)) goto ExF17;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType)); // are we in a water-type level?
    if ((!e->z)) goto DoBulletBills;
    smb_compare(e, e->x, 0x03); // are we past third enemy slot?
    if (e->c) goto ExF17;
    smb_set(e, &e->y, (uint8_t)0x00); // load default offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PseudoRandomBitReg + e->x)));
    smb_compare(e, e->a, 0xaa); // check first part of LSFR against preset value
    if ((!e->c)) goto ChkW2;
    smb_inc(e, &e->y); // otherwise increment

ChkW2: // check world number
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber));
    smb_compare(e, e->a, World2);
    if (e->z) goto Get17ID;
    smb_inc(e, &e->y); // otherwise increment

Get17ID:
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_and(e, &e->a, (uint8_t)0b00000001); // mask out all but last bit of offset
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SwimCC_IDData + e->y))); // load identifier for cheep-cheeps

Set17ID: // store whatever's in A as enemy identifier
    smb_write(e, (Enemy_ID + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BitMFilter));
    smb_compare(e, e->a, 0xff); // if not all bits set, skip init part and compare bits
    if ((!e->z)) goto GetRBit;
    smb_set(e, &e->a, (uint8_t)0x00); // initialize vertical position filter
    smb_write(e, BitMFilter, e->a);

GetRBit: // get first part of LSFR
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PseudoRandomBitReg + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00000111); // mask out all but 3 LSB

ChkRBit: // use as offset
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Bitmasks + e->y))); // load bitmask
    smb_bit(e, smb_read(e, (uint16_t)BitMFilter)); // perform AND on filter without changing it
    if (e->z) goto AddFBit;
    smb_inc(e, &e->y); // increment offset
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_and(e, &e->a, (uint8_t)0b00000111); // mask out all but 3 LSB thus keeping it 0-7
    goto ChkRBit; // do another check

AddFBit: // add bit to already set bits in filter
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BitMFilter));
    smb_write(e, BitMFilter, e->a); // and store
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy17YPosData + e->y))); // load vertical position using offset
    smb_push_ret(e, 286); goto PutAtRightExtent; Return_286: // set vertical position and other values
    smb_write(e, (Enemy_YMF_Dummy + e->x), e->a); // initialize dummy variable
    smb_set(e, &e->a, (uint8_t)0x20); // set timer
    smb_write(e, FrenzyEnemyTimer, e->a);
    goto CheckpointEnemyID; // process our new enemy object

DoBulletBills:
    smb_set(e, &e->y, (uint8_t)0xff); // start at beginning of enemy slots

BB_SLoop: // move onto the next slot
    smb_inc(e, &e->y);
    smb_compare(e, e->y, 0x05); // branch to play sound if we've done all slots
    if (e->c) goto FireBulletBill;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->y))); // if enemy buffer flag not set,
    if (e->z) goto BB_SLoop;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->y)));
    smb_compare(e, e->a, BulletBill_FrenzyVar); // check enemy identifier for
    if ((!e->z)) goto BB_SLoop;

ExF17: // if found, leave
    goto Return;

//------------------------------------------------------------------------

FireBulletBill:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Square2SoundQueue));
    smb_or(e, &e->a, (uint8_t)Sfx_Blast); // play fireworks/gunfire sound
    smb_write(e, Square2SoundQueue, e->a);
    smb_set(e, &e->a, (uint8_t)BulletBill_FrenzyVar); // load identifier for bullet bill object
    if ((!e->z)) goto Set17ID;

HandleGroupEnemies:
    smb_set(e, &e->y, (uint8_t)0x00); // load value for green koopa troopa
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x37); // subtract $37 from second byte read
    smb_pha(e); // save result in stack for now
    smb_compare(e, e->a, 0x04); // was byte in $3b-$3e range?
    if (e->c) goto SnglID;
    smb_pha(e); // save another copy to stack
    smb_set(e, &e->y, (uint8_t)Goomba); // load value for goomba enemy
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PrimaryHardMode)); // if primary hard mode flag not set,
    if (e->z) goto PullID;
    smb_set(e, &e->y, (uint8_t)BuzzyBeetle); // for buzzy beetle

PullID: // get second copy from stack
    smb_pla(e);

SnglID: // save enemy id here
    smb_write(e, 0x01, e->y);
    smb_set(e, &e->y, (uint8_t)0xb0); // load default y coordinate
    smb_and(e, &e->a, (uint8_t)0x02); // check to see if d1 was set
    if (e->z) goto SetYGp;
    smb_set(e, &e->y, (uint8_t)0x70); // otherwise branch and use default

SetYGp: // save y coordinate here
    smb_write(e, 0x00, e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenRight_PageLoc)); // get page number of right edge of screen
    smb_write(e, 0x02, e->a); // save here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenRight_X_Pos)); // get pixel coordinate of right edge
    smb_write(e, 0x03, e->a); // save here
    smb_set(e, &e->y, (uint8_t)0x02); // load two enemies by default
    smb_pla(e); // get first copy from stack
    smb_shr(e, &e->a, 1); // check to see if d0 was set
    if ((!e->c)) goto CntGrp;
    smb_inc(e, &e->y); // otherwise increment to three enemies

CntGrp: // save number of enemies here
    smb_write(e, NumberofGroupEnemies, e->y);

GrLoop: // start at beginning of enemy buffers
    smb_set(e, &e->x, (uint8_t)0xff);

GSltLp: // increment and branch if past
    smb_inc(e, &e->x);
    smb_compare(e, e->x, 0x05); // end of buffers
    if (e->c) goto NextED;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->x))); // check to see if enemy is already
    if ((!e->z)) goto GSltLp;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01));
    smb_write(e, (Enemy_ID + e->x), e->a); // store enemy object identifier
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02));
    smb_write(e, (Enemy_PageLoc + e->x), e->a); // store page location for enemy object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x03));
    smb_write(e, (Enemy_X_Position + e->x), e->a); // store x coordinate for enemy object
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x18); // add 24 pixels for next enemy
    smb_write(e, 0x03, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // add carry to page location for
    smb_add(e, &e->a, (uint8_t)0x00); // next enemy
    smb_write(e, 0x02, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // store y coordinate for enemy object
    smb_write(e, (Enemy_Y_Position + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x01); // activate flag for buffer, and
    smb_write(e, (Enemy_Y_HighPos + e->x), e->a); // put enemy within the screen vertically
    smb_write(e, (Enemy_Flag + e->x), e->a);
    smb_push_ret(e, 287); goto CheckpointEnemyID; Return_287: // process each enemy object separately
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)NumberofGroupEnemies, &tmp); smb_dec(e, p_tmp); } // do this until we run out of enemy objects
    if ((!e->z)) goto GrLoop;

NextED: // jump to increment data offset and leave
    goto Inc2B;

InitPiranhaPlant:
    smb_set(e, &e->a, (uint8_t)0x01); // set initial speed
    smb_write(e, (PiranhaPlant_Y_Speed + e->x), e->a);
    smb_shr(e, &e->a, 1);
    smb_write(e, (Enemy_State + e->x), e->a); // initialize enemy state and what would normally
    smb_write(e, (PiranhaPlant_MoveFlag + e->x), e->a); // be used as vertical speed, but not in this case
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    smb_write(e, (PiranhaPlantDownYPos + e->x), e->a); // save original vertical coordinate here
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x18);
    smb_write(e, (PiranhaPlantUpYPos + e->x), e->a); // save original vertical coordinate - 24 pixels here
    smb_set(e, &e->a, (uint8_t)0x09);
    goto SetBBox2; // set specific value for bounding box control

InitEnemyFrenzy:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // load enemy identifier
    smb_write(e, EnemyFrenzyBuffer, e->a); // save in enemy frenzy buffer
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x12); // subtract 12 and use as offset for jump engine
    switch (e->a)
    {
    case 0:
        goto LakituAndSpinyHandler;
    case 1:
        goto NoFrenzyCode;
    case 2:
        goto InitFlyingCheepCheep;
    case 3:
        goto InitBowserFlame;
    case 4:
        goto InitFireworks;
    case 5:
        goto BulletBillCheepCheep;
    }

NoFrenzyCode:
    goto Return;

//------------------------------------------------------------------------

EndFrenzy:
    smb_set(e, &e->y, (uint8_t)0x05); // start at last slot

LakituChk: // check enemy identifiers
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->y)));
    smb_compare(e, e->a, Lakitu); // for lakitu
    if ((!e->z)) goto NextFSlot;
    smb_set(e, &e->a, (uint8_t)0x01); // if found, set state
    smb_write(e, (Enemy_State + e->y), e->a);

NextFSlot: // move onto the next slot
    smb_dec(e, &e->y);
    if ((!e->n)) goto LakituChk;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, EnemyFrenzyBuffer, e->a); // empty enemy frenzy buffer
    smb_write(e, (Enemy_Flag + e->x), e->a); // disable enemy buffer flag for this object
    goto Return;

//------------------------------------------------------------------------

InitJumpGPTroopa:
    smb_set(e, &e->a, (uint8_t)0x02); // set for movement to the left
    smb_write(e, (Enemy_MovingDir + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0xf8); // set horizontal speed
    smb_write(e, (Enemy_X_Speed + e->x), e->a);

TallBBox2: // set specific value for bounding box control
    smb_set(e, &e->a, (uint8_t)0x03);

SetBBox2: // set bounding box control then leave
    smb_write(e, (Enemy_BoundBoxCtrl + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

InitBalPlatform:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_Y_Position + e->x), &tmp); smb_dec(e, p_tmp); } // raise vertical position by two pixels
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_Y_Position + e->x), &tmp); smb_dec(e, p_tmp); }
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode)); // if secondary hard mode flag not set,
    if ((!e->z)) goto AlignP;
    smb_set(e, &e->y, (uint8_t)0x02); // otherwise set value here
    smb_push_ret(e, 288); goto PosPlatform; Return_288: // do a sub to add or subtract pixels

AlignP: // set default value here for now
    smb_set(e, &e->y, (uint8_t)0xff);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BalPlatformAlignment)); // get current balance platform alignment
    smb_write(e, (Enemy_State + e->x), e->a); // set platform alignment to object state here
    if ((!e->n)) goto SetBPA;
    smb_set(e, &e->a, (uint8_t)e->x); // if old contents already $ff, put
    smb_set(e, &e->y, (uint8_t)e->a); // object offset as alignment to make next positive

SetBPA: // store whatever value's in Y here
    smb_write(e, BalPlatformAlignment, e->y);
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (Enemy_MovingDir + e->x), e->a); // init moving direction
    smb_set(e, &e->y, (uint8_t)e->a); // init Y
    smb_push_ret(e, 289); goto PosPlatform; Return_289: // do a sub to add 8 pixels, then run shared code here

InitDropPlatform:
    smb_set(e, &e->a, (uint8_t)0xff);
    smb_write(e, (PlatformCollisionFlag + e->x), e->a); // set some value here
    goto CommonPlatCode; // then jump ahead to execute more code

InitHoriPlatform:
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (XMoveSecondaryCounter + e->x), e->a); // init one of the moving counters
    goto CommonPlatCode; // jump ahead to execute more code

InitVertPlatform:
    smb_set(e, &e->y, (uint8_t)0x40); // set default value here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // check vertical position
    if ((!e->n)) goto SetYO;
    smb_xor(e, &e->a, (uint8_t)0xff);
    e->c = (uint8_t)0; // otherwise get two's compliment
    smb_add(e, &e->a, (uint8_t)0x01);
    smb_set(e, &e->y, (uint8_t)0xc0); // get alternate value to add to vertical position

SetYO: // save as top vertical position
    smb_write(e, (YPlatformTopYPos + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)e->y);
    e->c = (uint8_t)0; // load value from earlier, add number of pixels
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // to vertical position
    smb_write(e, (YPlatformCenterYPos + e->x), e->a); // save result as central vertical position

CommonPlatCode:
    smb_push_ret(e, 290); goto InitVStf; Return_290: // do a sub to init certain other values

SPBBox: // set default bounding box size control
    smb_set(e, &e->a, (uint8_t)0x05);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType));
    smb_compare(e, e->y, 0x03); // check for castle-type level
    if (e->z) goto CasPBB;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode)); // otherwise check for secondary hard mode flag
    if ((!e->z)) goto CasPBB;
    smb_set(e, &e->a, (uint8_t)0x06); // use alternate value if not castle or secondary not set

CasPBB: // set bounding box size control here and leave
    smb_write(e, (Enemy_BoundBoxCtrl + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

LargeLiftUp:
    smb_push_ret(e, 291); goto PlatLiftUp; Return_291: // execute code for platforms going up
    goto LargeLiftBBox; // overwrite bounding box for large platforms

LargeLiftDown:
    smb_push_ret(e, 292); goto PlatLiftDown; Return_292: // execute code for platforms going down

LargeLiftBBox:
    goto SPBBox; // jump to overwrite bounding box size control

PlatLiftUp:
    smb_set(e, &e->a, (uint8_t)0x10); // set movement amount here
    smb_write(e, (Enemy_Y_MoveForce + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0xff); // set moving speed for platforms going up
    smb_write(e, (Enemy_Y_Speed + e->x), e->a);
    goto CommonSmallLift; // skip ahead to part we should be executing

PlatLiftDown:
    smb_set(e, &e->a, (uint8_t)0xf0); // set movement amount here
    smb_write(e, (Enemy_Y_MoveForce + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x00); // set moving speed for platforms going down
    smb_write(e, (Enemy_Y_Speed + e->x), e->a);

CommonSmallLift:
    smb_set(e, &e->y, (uint8_t)0x01);
    smb_push_ret(e, 293); goto PosPlatform; Return_293: // do a sub to add 12 pixels due to preset value
    smb_set(e, &e->a, (uint8_t)0x04);
    smb_write(e, (Enemy_BoundBoxCtrl + e->x), e->a); // set bounding box control for small platforms
    goto Return;

//------------------------------------------------------------------------

PosPlatform:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x))); // get horizontal coordinate
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlatPosDataLow + e->y))); // add or subtract pixels depending on offset
    smb_write(e, (Enemy_X_Position + e->x), e->a); // store as new horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->x)));
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlatPosDataHigh + e->y))); // add or subtract page location depending on offset
    smb_write(e, (Enemy_PageLoc + e->x), e->a); // store as new page location
    goto Return; // and go back

//------------------------------------------------------------------------

EndOfEnemyInitCode:
    goto Return;

//------------------------------------------------------------------------

RunEnemyObjectsCore:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get offset for enemy object buffer
    smb_set(e, &e->a, (uint8_t)0x00); // load value 0 for jump engine by default
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->y, 0x15); // if enemy object < $15, use default value
    if ((!e->c)) goto JmpEO;
    smb_set(e, &e->a, (uint8_t)e->y); // otherwise subtract $14 from the value and use
    smb_sub(e, &e->a, (uint8_t)0x14); // as value for jump engine

JmpEO:
    switch (e->a)
    {
    case 0:
        goto RunNormalEnemies; // for objects $00-$14
    case 1:
        goto RunBowserFlame; // for objects $15-$1f
    case 2:
        goto RunFireworks;
    case 3:
        goto NoRunCode;
    case 4:
        goto NoRunCode;
    case 5:
        goto NoRunCode;
    case 6:
        goto NoRunCode;
    case 7:
        goto RunFirebarObj;
    case 8:
        goto RunFirebarObj;
    case 9:
        goto RunFirebarObj;
    case 10:
        goto RunFirebarObj;
    case 11:
        goto RunFirebarObj;
    case 12:
        goto RunFirebarObj; // for objects $20-$2f
    case 13:
        goto RunFirebarObj;
    case 14:
        goto RunFirebarObj;
    case 15:
        goto NoRunCode;
    case 16:
        goto RunLargePlatform;
    case 17:
        goto RunLargePlatform;
    case 18:
        goto RunLargePlatform;
    case 19:
        goto RunLargePlatform;
    case 20:
        goto RunLargePlatform;
    case 21:
        goto RunLargePlatform;
    case 22:
        goto RunLargePlatform;
    case 23:
        goto RunSmallPlatform;
    case 24:
        goto RunSmallPlatform;
    case 25:
        goto RunBowser;
    case 26:
        goto PowerUpObjHandler;
    case 27:
        goto VineObjectHandler;
    case 28:
        goto NoRunCode; // for objects $30-$35
    case 29:
        goto RunStarFlagObj;
    case 30:
        goto JumpspringHandler;
    case 31:
        goto NoRunCode;
    case 32:
        goto WarpZoneObject;
    case 33:
        goto RunRetainerObj;
    }

NoRunCode:
    goto Return;

//------------------------------------------------------------------------

RunRetainerObj:
    smb_push_ret(e, 294); goto GetEnemyOffscreenBits; Return_294:
    smb_push_ret(e, 295); goto RelativeEnemyPosition; Return_295:
    goto EnemyGfxHandler;

RunNormalEnemies:
    smb_set(e, &e->a, (uint8_t)0x00); // init sprite attributes
    smb_write(e, (Enemy_SprAttrib + e->x), e->a);
    smb_push_ret(e, 296); goto GetEnemyOffscreenBits; Return_296:
    smb_push_ret(e, 297); goto RelativeEnemyPosition; Return_297:
    smb_push_ret(e, 298); goto EnemyGfxHandler; Return_298:
    smb_push_ret(e, 299); goto GetEnemyBoundBox; Return_299:
    smb_push_ret(e, 300); goto EnemyToBGCollisionDet; Return_300:
    smb_push_ret(e, 301); goto EnemiesCollision; Return_301:
    smb_push_ret(e, 302); goto PlayerEnemyCollision; Return_302:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if master timer control set, skip to last routine
    if ((!e->z)) goto SkipMove;
    smb_push_ret(e, 303); goto EnemyMovementSubs; Return_303:

SkipMove:
    goto OffscreenBoundsCheck;

EnemyMovementSubs:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    switch (e->a)
    {
    case 0:
        goto MoveNormalEnemy; // only objects $00-$14 use this table
    case 1:
        goto MoveNormalEnemy;
    case 2:
        goto MoveNormalEnemy;
    case 3:
        goto MoveNormalEnemy;
    case 4:
        goto MoveNormalEnemy;
    case 5:
        goto ProcHammerBro;
    case 6:
        goto MoveNormalEnemy;
    case 7:
        goto MoveBloober;
    case 8:
        goto MoveBulletBill;
    case 9:
        goto NoMoveCode;
    case 10:
        goto MoveSwimmingCheepCheep;
    case 11:
        goto MoveSwimmingCheepCheep;
    case 12:
        goto MovePodoboo;
    case 13:
        goto MovePiranhaPlant;
    case 14:
        goto MoveJumpingEnemy;
    case 15:
        goto ProcMoveRedPTroopa;
    case 16:
        goto MoveFlyGreenPTroopa;
    case 17:
        goto MoveLakitu;
    case 18:
        goto MoveNormalEnemy;
    case 19:
        goto NoMoveCode; // dummy
    case 20:
        goto MoveFlyingCheepCheep;
    }

NoMoveCode:
    goto Return;

//------------------------------------------------------------------------

RunBowserFlame:
    smb_push_ret(e, 304); goto ProcBowserFlame; Return_304:
    smb_push_ret(e, 305); goto GetEnemyOffscreenBits; Return_305:
    smb_push_ret(e, 306); goto RelativeEnemyPosition; Return_306:
    smb_push_ret(e, 307); goto GetEnemyBoundBox; Return_307:
    smb_push_ret(e, 308); goto PlayerEnemyCollision; Return_308:
    goto OffscreenBoundsCheck;

RunFirebarObj:
    smb_push_ret(e, 309); goto ProcFirebar; Return_309:
    goto OffscreenBoundsCheck;

RunSmallPlatform:
    smb_push_ret(e, 310); goto GetEnemyOffscreenBits; Return_310:
    smb_push_ret(e, 311); goto RelativeEnemyPosition; Return_311:
    smb_push_ret(e, 312); goto SmallPlatformBoundBox; Return_312:
    smb_push_ret(e, 313); goto SmallPlatformCollision; Return_313:
    smb_push_ret(e, 314); goto RelativeEnemyPosition; Return_314:
    smb_push_ret(e, 315); goto DrawSmallPlatform; Return_315:
    smb_push_ret(e, 316); goto MoveSmallPlatform; Return_316:
    goto OffscreenBoundsCheck;

RunLargePlatform:
    smb_push_ret(e, 317); goto GetEnemyOffscreenBits; Return_317:
    smb_push_ret(e, 318); goto RelativeEnemyPosition; Return_318:
    smb_push_ret(e, 319); goto LargePlatformBoundBox; Return_319:
    smb_push_ret(e, 320); goto LargePlatformCollision; Return_320:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if master timer control set,
    if ((!e->z)) goto SkipPT;
    smb_push_ret(e, 321); goto LargePlatformSubroutines; Return_321:

SkipPT:
    smb_push_ret(e, 322); goto RelativeEnemyPosition; Return_322:
    smb_push_ret(e, 323); goto DrawLargePlatform; Return_323:
    goto OffscreenBoundsCheck;

LargePlatformSubroutines:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // subtract $24 to get proper offset for jump table
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x24);
    switch (e->a)
    {
    case 0:
        goto BalancePlatform; // table used by objects $24-$2a
    case 1:
        goto YMovingPlatform;
    case 2:
        goto MoveLargeLiftPlat;
    case 3:
        goto MoveLargeLiftPlat;
    case 4:
        goto XMovingPlatform;
    case 5:
        goto DropPlatform;
    case 6:
        goto RightPlatform;
    }

EraseEnemyObject:
    smb_set(e, &e->a, (uint8_t)0x00); // clear all enemy object variables
    smb_write(e, (Enemy_Flag + e->x), e->a);
    smb_write(e, (Enemy_ID + e->x), e->a);
    smb_write(e, (Enemy_State + e->x), e->a);
    smb_write(e, (FloateyNum_Control + e->x), e->a);
    smb_write(e, (EnemyIntervalTimer + e->x), e->a);
    smb_write(e, (ShellChainCounter + e->x), e->a);
    smb_write(e, (Enemy_SprAttrib + e->x), e->a);
    smb_write(e, (EnemyFrameTimer + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

MovePodoboo:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyIntervalTimer + e->x))); // check enemy timer
    if ((!e->z)) goto PdbM;
    smb_push_ret(e, 324); goto InitPodoboo; Return_324: // otherwise set up podoboo again
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PseudoRandomBitReg + 1) + e->x))); // get part of LSFR
    smb_or(e, &e->a, (uint8_t)0b10000000); // set d7
    smb_write(e, (Enemy_Y_MoveForce + e->x), e->a); // store as movement force
    smb_and(e, &e->a, (uint8_t)0b00001111); // mask out high nybble
    smb_or(e, &e->a, (uint8_t)0x06); // set for at least six intervals
    smb_write(e, (EnemyIntervalTimer + e->x), e->a); // store as new enemy timer
    smb_set(e, &e->a, (uint8_t)0xf9);
    smb_write(e, (Enemy_Y_Speed + e->x), e->a); // set vertical speed to move podoboo upwards

PdbM: // branch to impose gravity on podoboo
    goto MoveJ_EnemyVertically;

ProcHammerBro:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // check hammer bro's enemy state for d5 set
    smb_and(e, &e->a, (uint8_t)0b00100000);
    if (e->z) goto ChkJH;
    goto MoveDefeatedEnemy; // otherwise jump to something else

ChkJH: // check jump timer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(HammerBroJumpTimer + e->x)));
    if (e->z) goto HammerBroJumpCode;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(HammerBroJumpTimer + e->x), &tmp); smb_dec(e, p_tmp); } // otherwise decrement jump timer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_OffscreenBits));
    smb_and(e, &e->a, (uint8_t)0b00001100); // check offscreen bits
    if ((!e->z)) goto MoveHammerBroXDir;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(HammerThrowingTimer + e->x))); // check hammer throwing timer
    if ((!e->z)) goto DecHT;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode)); // otherwise get secondary hard mode flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(HammerThrowTmrData + e->y))); // get timer data using flag as offset
    smb_write(e, (HammerThrowingTimer + e->x), e->a); // set as new timer
    smb_push_ret(e, 325); goto SpawnHammerObj; Return_325: // do a sub here to spawn hammer object
    if ((!e->c)) goto DecHT;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_or(e, &e->a, (uint8_t)0b00001000); // set d3 in enemy state for hammer throw
    smb_write(e, (Enemy_State + e->x), e->a);
    goto MoveHammerBroXDir; // jump to move hammer bro

DecHT: // decrement timer
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(HammerThrowingTimer + e->x), &tmp); smb_dec(e, p_tmp); }
    goto MoveHammerBroXDir; // jump to move hammer bro

HammerBroJumpCode:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // get hammer bro's enemy state
    smb_and(e, &e->a, (uint8_t)0b00000111); // mask out all but 3 LSB
    smb_compare(e, e->a, 0x01); // check for d0 set (for jumping)
    if (e->z) goto MoveHammerBroXDir;
    smb_set(e, &e->a, (uint8_t)0x00); // load default value here
    smb_write(e, 0x00, e->a); // save into temp variable for now
    smb_set(e, &e->y, (uint8_t)0xfa); // set default vertical speed
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // check hammer bro's vertical coordinate
    if (e->n) goto SetHJ;
    smb_set(e, &e->y, (uint8_t)0xfd); // otherwise set alternate vertical speed
    smb_compare(e, e->a, 0x70); // check to see if hammer bro is above the middle of screen
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_inc(e, p_tmp); } // increment preset value to $01
    if ((!e->c)) goto SetHJ;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_dec(e, p_tmp); } // otherwise return value to $00
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PseudoRandomBitReg + 1) + e->x))); // get part of LSFR, mask out all but LSB
    smb_and(e, &e->a, (uint8_t)0x01);
    if ((!e->z)) goto SetHJ;
    smb_set(e, &e->y, (uint8_t)0xfa); // otherwise reset to default vertical speed

SetHJ: // set vertical speed for jumping
    smb_write(e, (Enemy_Y_Speed + e->x), e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // set d0 in enemy state for jumping
    smb_or(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_State + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // load preset value here to use as bitmask
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PseudoRandomBitReg + 2) + e->x))); // and do bit-wise comparison with part of LSFR
    smb_set(e, &e->y, (uint8_t)e->a); // then use as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode)); // check secondary hard mode flag
    if ((!e->z)) goto HJump;
    smb_set(e, &e->y, (uint8_t)e->a); // if secondary hard mode flag clear, set offset to 0

HJump: // get jump length timer data using offset from before
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(HammerBroJumpLData + e->y)));
    smb_write(e, (EnemyFrameTimer + e->x), e->a); // save in enemy timer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PseudoRandomBitReg + 1) + e->x)));
    smb_or(e, &e->a, (uint8_t)0b11000000); // get contents of part of LSFR, set d7 and d6, then
    smb_write(e, (HammerBroJumpTimer + e->x), e->a); // store in jump timer

MoveHammerBroXDir:
    smb_set(e, &e->y, (uint8_t)0xfc); // move hammer bro a little to the left
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b01000000); // change hammer bro's direction every 64 frames
    if ((!e->z)) goto Shimmy;
    smb_set(e, &e->y, (uint8_t)0x04); // if d6 set in counter, move him a little to the right

Shimmy: // store horizontal speed
    smb_write(e, (Enemy_X_Speed + e->x), e->y);
    smb_set(e, &e->y, (uint8_t)0x01); // set to face right by default
    smb_push_ret(e, 326); goto PlayerEnemyDiff; Return_326: // get horizontal difference between player and hammer bro
    if (e->n) goto SetShim;
    smb_inc(e, &e->y); // set to face left
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyIntervalTimer + e->x))); // check walking timer
    if ((!e->z)) goto SetShim;
    smb_set(e, &e->a, (uint8_t)0xf8);
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // otherwise, make the hammer bro walk left towards player

SetShim: // set moving direction
    smb_write(e, (Enemy_MovingDir + e->x), e->y);

MoveNormalEnemy:
    smb_set(e, &e->y, (uint8_t)0x00); // init Y to leave horizontal movement as-is
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_and(e, &e->a, (uint8_t)0b01000000); // check enemy state for d6 set, if set skip
    if ((!e->z)) goto FallE;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_shl(e, &e->a, 1); // check enemy state for d7 set
    if (e->c) goto SteadM;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00100000); // check enemy state for d5 set
    if ((!e->z)) goto MoveDefeatedEnemy;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00000111); // check d2-d0 of enemy state for any set bits
    if (e->z) goto SteadM;
    smb_compare(e, e->a, 0x05);
    if (e->z) goto FallE;
    smb_compare(e, e->a, 0x03);
    if (e->c) goto ReviveStunned;

FallE: // do a sub here to move enemy downwards
    smb_push_ret(e, 327); goto MoveD_EnemyVertically; Return_327:
    smb_set(e, &e->y, (uint8_t)0x00);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // check for enemy state $02
    smb_compare(e, e->a, 0x02);
    if (e->z) goto MEHor;
    smb_and(e, &e->a, (uint8_t)0b01000000); // check for d6 set
    if (e->z) goto SteadM;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, PowerUpObject); // check for power-up object
    if (e->z) goto SteadM;
    if ((!e->z)) goto SlowM;

MEHor: // jump here to move enemy horizontally for <> $2e and d6 set
    goto MoveEnemyHorizontally;

SlowM: // if branched here, increment Y to slow horizontal movement
    smb_set(e, &e->y, (uint8_t)0x01);

SteadM: // get current horizontal speed
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Speed + e->x)));
    smb_pha(e); // save to stack
    if ((!e->n)) goto AddHS;
    smb_inc(e, &e->y);
    smb_inc(e, &e->y); // otherwise increment Y to next data

AddHS:
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(XSpeedAdderData + e->y))); // add value here to slow enemy down if necessary
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // save as horizontal speed temporarily
    smb_push_ret(e, 328); goto MoveEnemyHorizontally; Return_328: // then do a sub to move horizontally
    smb_pla(e);
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // get old horizontal speed from stack and return to
    goto Return; // original memory location, then leave

//------------------------------------------------------------------------

ReviveStunned:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyIntervalTimer + e->x))); // if enemy timer not expired yet,
    if ((!e->z)) goto ChkKillGoomba;
    smb_write(e, (Enemy_State + e->x), e->a); // otherwise initialize enemy state to normal
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0x01); // get d0 of frame counter
    smb_set(e, &e->y, (uint8_t)e->a); // use as Y and increment for movement direction
    smb_inc(e, &e->y);
    smb_write(e, (Enemy_MovingDir + e->x), e->y); // store as pseudorandom movement direction
    smb_dec(e, &e->y); // decrement for use as pointer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PrimaryHardMode)); // check primary hard mode flag
    if (e->z) goto SetRSpd;
    smb_inc(e, &e->y);
    smb_inc(e, &e->y); // otherwise increment 2 bytes to next data

SetRSpd: // load and store new horizontal speed
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(RevivedXSpeed + e->y)));
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // and leave
    goto Return;

//------------------------------------------------------------------------

MoveDefeatedEnemy:
    smb_push_ret(e, 329); goto MoveD_EnemyVertically; Return_329: // execute sub to move defeated enemy downwards
    goto MoveEnemyHorizontally; // now move defeated enemy horizontally

ChkKillGoomba:
    smb_compare(e, e->a, 0x0e); // check to see if enemy timer has reached
    if ((!e->z)) goto NKGmba;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, Goomba); // check for goomba object
    if ((!e->z)) goto NKGmba;
    smb_push_ret(e, 330); goto EraseEnemyObject; Return_330: // otherwise, kill this goomba object

NKGmba: // leave!
    goto Return;

//------------------------------------------------------------------------

MoveJumpingEnemy:
    smb_push_ret(e, 331); goto MoveJ_EnemyVertically; Return_331: // do a sub to impose gravity on green paratroopa
    goto MoveEnemyHorizontally; // jump to move enemy horizontally

ProcMoveRedPTroopa:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Speed + e->x)));
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_MoveForce + e->x))); // check for any vertical force or speed
    if ((!e->z)) goto MoveRedPTUpOrDown;
    smb_write(e, (Enemy_YMF_Dummy + e->x), e->a); // initialize something here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // check current vs. original vertical coordinate
    smb_compare(e, e->a, smb_read(e, (uint16_t)(RedPTroopaOrigXPos + e->x)));
    if (e->c) goto MoveRedPTUpOrDown;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_and(e, &e->a, (uint8_t)0b00000111); // mask out all but 3 LSB
    if ((!e->z)) goto NoIncPT;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_Y_Position + e->x), &tmp); smb_inc(e, p_tmp); } // otherwise increment red paratroopa's vertical position

NoIncPT: // leave
    goto Return;

//------------------------------------------------------------------------

MoveRedPTUpOrDown:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // check current vs. central vertical coordinate
    smb_compare(e, e->a, smb_read(e, (uint16_t)(RedPTroopaCenterYPos + e->x)));
    if ((!e->c)) goto MovPTDwn;
    goto MoveRedPTroopaUp; // otherwise jump to move upwards

MovPTDwn: // move downwards
    goto MoveRedPTroopaDown;

MoveFlyGreenPTroopa:
    smb_push_ret(e, 332); goto XMoveCntr_GreenPTroopa; Return_332: // do sub to increment primary and secondary counters
    smb_push_ret(e, 333); goto MoveWithXMCntrs; Return_333: // do sub to move green paratroopa accordingly, and horizontally
    smb_set(e, &e->y, (uint8_t)0x01); // set Y to move green paratroopa down
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b00000011); // check frame counter 2 LSB for any bits set
    if ((!e->z)) goto NoMGPT;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b01000000); // check frame counter for d6 set
    if ((!e->z)) goto YSway;
    smb_set(e, &e->y, (uint8_t)0xff); // otherwise set Y to move green paratroopa up

YSway: // store adder here
    smb_write(e, 0x00, e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    e->c = (uint8_t)0; // add or subtract from vertical position
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // to give green paratroopa a wavy flight
    smb_write(e, (Enemy_Y_Position + e->x), e->a);

NoMGPT: // leave!
    goto Return;

//------------------------------------------------------------------------

XMoveCntr_GreenPTroopa:
    smb_set(e, &e->a, (uint8_t)0x13); // load preset maximum value for secondary counter

XMoveCntr_Platform:
    smb_write(e, 0x01, e->a); // store value here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b00000011); // branch to leave if not on
    if ((!e->z)) goto NoIncXM;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(XMoveSecondaryCounter + e->x))); // get secondary counter
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(XMovePrimaryCounter + e->x))); // get primary counter
    smb_shr(e, &e->a, 1);
    if (e->c) goto DecSeXM;
    smb_compare(e, e->y, smb_read(e, (uint16_t)0x01)); // compare secondary counter to preset maximum value
    if (e->z) goto IncPXM;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(XMoveSecondaryCounter + e->x), &tmp); smb_inc(e, p_tmp); } // increment secondary counter and leave

NoIncXM:
    goto Return;

//------------------------------------------------------------------------

IncPXM: // increment primary counter and leave
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(XMovePrimaryCounter + e->x), &tmp); smb_inc(e, p_tmp); }
    goto Return;

//------------------------------------------------------------------------

DecSeXM: // put secondary counter in A
    smb_set(e, &e->a, (uint8_t)e->y);
    if (e->z) goto IncPXM;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(XMoveSecondaryCounter + e->x), &tmp); smb_dec(e, p_tmp); } // otherwise decrement secondary counter and leave
    goto Return;

//------------------------------------------------------------------------

MoveWithXMCntrs:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(XMoveSecondaryCounter + e->x))); // save secondary counter to stack
    smb_pha(e);
    smb_set(e, &e->y, (uint8_t)0x01); // set value here by default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(XMovePrimaryCounter + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00000010); // if d1 of primary counter is
    if ((!e->z)) goto XMRight;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(XMoveSecondaryCounter + e->x)));
    smb_xor(e, &e->a, (uint8_t)0xff); // otherwise change secondary
    e->c = (uint8_t)0; // counter to two's compliment
    smb_add(e, &e->a, (uint8_t)0x01);
    smb_write(e, (XMoveSecondaryCounter + e->x), e->a);
    smb_set(e, &e->y, (uint8_t)0x02); // load alternate value here

XMRight: // store as moving direction
    smb_write(e, (Enemy_MovingDir + e->x), e->y);
    smb_push_ret(e, 334); goto MoveEnemyHorizontally; Return_334:
    smb_write(e, 0x00, e->a); // save value obtained from sub here
    smb_pla(e); // get secondary counter from stack
    smb_write(e, (XMoveSecondaryCounter + e->x), e->a); // and return to original place
    goto Return;

//------------------------------------------------------------------------

MoveBloober:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00100000); // check enemy state for d5 set
    if ((!e->z)) goto MoveDefeatedBloober;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode)); // use secondary hard mode flag as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PseudoRandomBitReg + 1) + e->x))); // get LSFR
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BlooberBitmasks + e->y))); // mask out bits in LSFR using bitmask loaded with offset
    if ((!e->z)) goto BlooberSwim;
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_shr(e, &e->a, 1); // check to see if on second or fourth slot (1 or 3)
    if ((!e->c)) goto FBLeft;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_MovingDir)); // otherwise, load player's moving direction and
    if (e->c) goto SBMDir;

FBLeft: // set left moving direction by default
    smb_set(e, &e->y, (uint8_t)0x02);
    smb_push_ret(e, 335); goto PlayerEnemyDiff; Return_335: // get horizontal difference between player and bloober
    if ((!e->n)) goto SBMDir;
    smb_dec(e, &e->y); // otherwise decrement to set right moving direction

SBMDir: // set moving direction of bloober, then continue on here
    smb_write(e, (Enemy_MovingDir + e->x), e->y);

BlooberSwim:
    smb_push_ret(e, 336); goto ProcSwimmingB; Return_336: // execute sub to make bloober swim characteristically
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get vertical coordinate
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_MoveForce + e->x))); // subtract movement force
    smb_compare(e, e->a, 0x20); // check to see if position is above edge of status bar
    if ((!e->c)) goto SwimX;
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // otherwise, set new vertical position, make bloober swim

SwimX: // check moving direction
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_MovingDir + e->x)));
    smb_dec(e, &e->y);
    if ((!e->z)) goto LeftSwim;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x)));
    e->c = (uint8_t)0; // add movement speed to horizontal coordinate
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BlooperMoveSpeed + e->x)));
    smb_write(e, (Enemy_X_Position + e->x), e->a); // store result as new horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->x)));
    smb_add(e, &e->a, (uint8_t)0x00); // add carry to page location
    smb_write(e, (Enemy_PageLoc + e->x), e->a); // store as new page location and leave
    goto Return;

//------------------------------------------------------------------------

LeftSwim:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x)));
    e->c = (uint8_t)1; // subtract movement speed from horizontal coordinate
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BlooperMoveSpeed + e->x)));
    smb_write(e, (Enemy_X_Position + e->x), e->a); // store result as new horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->x)));
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow from page location
    smb_write(e, (Enemy_PageLoc + e->x), e->a); // store as new page location and leave
    goto Return;

//------------------------------------------------------------------------

MoveDefeatedBloober:
    goto MoveEnemySlowVert; // jump to move defeated bloober downwards

ProcSwimmingB:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BlooperMoveCounter + e->x))); // get enemy's movement counter
    smb_and(e, &e->a, (uint8_t)0b00000010); // check for d1 set
    if ((!e->z)) goto ChkForFloatdown;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b00000111); // get 3 LSB of frame counter
    smb_pha(e); // and save it to the stack
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BlooperMoveCounter + e->x))); // get enemy's movement counter
    smb_shr(e, &e->a, 1); // check for d0 set
    if (e->c) goto SlowSwim;
    smb_pla(e); // pull 3 LSB of frame counter from the stack
    if ((!e->z)) goto BSwimE;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_MoveForce + e->x)));
    e->c = (uint8_t)0; // add to movement force to speed up swim
    smb_add(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_Y_MoveForce + e->x), e->a); // set movement force
    smb_write(e, (BlooperMoveSpeed + e->x), e->a); // set as movement speed
    smb_compare(e, e->a, 0x02);
    if ((!e->z)) goto BSwimE;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(BlooperMoveCounter + e->x), &tmp); smb_inc(e, p_tmp); } // otherwise increment movement counter

BSwimE:
    goto Return;

//------------------------------------------------------------------------

SlowSwim:
    smb_pla(e); // pull 3 LSB of frame counter from the stack
    if ((!e->z)) goto NoSSw;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_MoveForce + e->x)));
    e->c = (uint8_t)1; // subtract from movement force to slow swim
    smb_sub(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_Y_MoveForce + e->x), e->a); // set movement force
    smb_write(e, (BlooperMoveSpeed + e->x), e->a); // set as movement speed
    if ((!e->z)) goto NoSSw;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(BlooperMoveCounter + e->x), &tmp); smb_inc(e, p_tmp); } // otherwise increment movement counter
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, (EnemyIntervalTimer + e->x), e->a); // set enemy's timer

NoSSw: // leave
    goto Return;

//------------------------------------------------------------------------

ChkForFloatdown:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyIntervalTimer + e->x))); // get enemy timer
    if (e->z) goto ChkNearPlayer;

Floatdown:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_shr(e, &e->a, 1); // check for d0 set
    if (e->c) goto NoFD;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_Y_Position + e->x), &tmp); smb_inc(e, p_tmp); } // otherwise increment vertical coordinate

NoFD: // leave
    goto Return;

//------------------------------------------------------------------------

ChkNearPlayer:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get vertical coordinate
    smb_add(e, &e->a, (uint8_t)0x10); // add sixteen pixels
    smb_compare(e, e->a, smb_read(e, (uint16_t)Player_Y_Position)); // compare result with player's vertical coordinate
    if ((!e->c)) goto Floatdown;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (BlooperMoveCounter + e->x), e->a); // otherwise nullify movement counter
    goto Return;

//------------------------------------------------------------------------

MoveBulletBill:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // check bullet bill's enemy object state for d5 set
    smb_and(e, &e->a, (uint8_t)0b00100000);
    if (e->z) goto NotDefB;
    goto MoveJ_EnemyVertically; // otherwise jump to move defeated bullet bill downwards

NotDefB: // set bullet bill's horizontal speed
    smb_set(e, &e->a, (uint8_t)0xe8);
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // and move it accordingly (note: this bullet bill
    goto MoveEnemyHorizontally; // object occurs in frenzy object $17, not from cannons)

MoveSwimmingCheepCheep:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // check cheep-cheep's enemy object state
    smb_and(e, &e->a, (uint8_t)0b00100000); // for d5 set
    if (e->z) goto CCSwim;
    goto MoveEnemySlowVert; // otherwise jump to move defeated cheep-cheep downwards

CCSwim: // save enemy state in $03
    smb_write(e, 0x03, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // get enemy identifier
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x0a); // subtract ten for cheep-cheep identifiers
    smb_set(e, &e->y, (uint8_t)e->a); // use as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SwimCCXMoveData + e->y))); // load value here
    smb_write(e, 0x02, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_MoveForce + e->x))); // load horizontal force
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // subtract preset value from horizontal force
    smb_write(e, (Enemy_X_MoveForce + e->x), e->a); // store as new horizontal force
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x))); // get horizontal coordinate
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow (thus moving it slowly)
    smb_write(e, (Enemy_X_Position + e->x), e->a); // and save as new horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->x)));
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow again, this time from the
    smb_write(e, (Enemy_PageLoc + e->x), e->a); // page location, then save
    smb_set(e, &e->a, (uint8_t)0x20);
    smb_write(e, 0x02, e->a); // save new value here
    smb_compare(e, e->x, 0x02); // check enemy object offset
    if ((!e->c)) goto ExSwCC;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(CheepCheepMoveMFlag + e->x))); // check movement flag
    smb_compare(e, e->a, 0x10); // if movement speed set to $00,
    if ((!e->c)) goto CCSwimUpwards;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_YMF_Dummy + e->x)));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // add preset value to dummy variable to get carry
    smb_write(e, (Enemy_YMF_Dummy + e->x), e->a); // and save dummy
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get vertical coordinate
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x03)); // add carry to it plus enemy state to slowly move it downwards
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // save as new vertical coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_HighPos + e->x)));
    smb_add(e, &e->a, (uint8_t)0x00); // add carry to page location and
    goto ChkSwimYPos; // jump to end of movement code

CCSwimUpwards:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_YMF_Dummy + e->x)));
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // subtract preset value to dummy variable to get borrow
    smb_write(e, (Enemy_YMF_Dummy + e->x), e->a); // and save dummy
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get vertical coordinate
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x03)); // subtract borrow to it plus enemy state to slowly move it upwards
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // save as new vertical coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_HighPos + e->x)));
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow from page location

ChkSwimYPos:
    smb_write(e, (Enemy_Y_HighPos + e->x), e->a); // save new page location here
    smb_set(e, &e->y, (uint8_t)0x00); // load movement speed to upwards by default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get vertical coordinate
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(CheepCheepOrigYPos + e->x))); // subtract original coordinate from current
    if ((!e->n)) goto YPDiff;
    smb_set(e, &e->y, (uint8_t)0x10); // otherwise load movement speed to downwards
    smb_xor(e, &e->a, (uint8_t)0xff);
    e->c = (uint8_t)0; // get two's compliment of result
    smb_add(e, &e->a, (uint8_t)0x01); // to obtain total difference of original vs. current

YPDiff: // if difference between original vs. current vertical
    smb_compare(e, e->a, 0x0f);
    if ((!e->c)) goto ExSwCC;
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_write(e, (CheepCheepMoveMFlag + e->x), e->a); // otherwise change movement speed

ExSwCC: // leave
    goto Return;

//------------------------------------------------------------------------

ProcFirebar:
    smb_push_ret(e, 337); goto GetEnemyOffscreenBits; Return_337: // get offscreen information
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_OffscreenBits)); // check for d3 set
    smb_and(e, &e->a, (uint8_t)0b00001000); // if so, branch to leave
    if ((!e->z)) goto SkipFBar;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if master timer control set, branch
    if ((!e->z)) goto SusFbar;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarSpinSpeed + e->x))); // load spinning speed of firebar
    smb_push_ret(e, 338); goto FirebarSpin; Return_338: // modify current spinstate
    smb_and(e, &e->a, (uint8_t)0b00011111); // mask out all but 5 LSB
    smb_write(e, (FirebarSpinState_High + e->x), e->a); // and store as new high byte of spinstate

SusFbar: // get high byte of spinstate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarSpinState_High + e->x)));
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check enemy identifier
    smb_compare(e, e->y, 0x1f);
    if ((!e->c)) goto SetupGFB;
    smb_compare(e, e->a, 0x08); // check high byte of spinstate
    if (e->z) goto SkpFSte;
    smb_compare(e, e->a, 0x18);
    if ((!e->z)) goto SetupGFB;

SkpFSte:
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x01); // add one to spinning thing to avoid horizontal state
    smb_write(e, (FirebarSpinState_High + e->x), e->a);

SetupGFB: // save high byte of spinning thing, modified or otherwise
    smb_write(e, 0xef, e->a);
    smb_push_ret(e, 339); goto RelativeEnemyPosition; Return_339: // get relative coordinates to screen
    smb_push_ret(e, 340); goto GetFirebarPosition; Return_340: // do a sub here (residual, too early to be used now)
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x))); // get OAM data offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_YPos)); // get relative vertical coordinate
    smb_write(e, (Sprite_Y_Position + e->y), e->a); // store as Y in OAM data
    smb_write(e, 0x07, e->a); // also save here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos)); // get relative horizontal coordinate
    smb_write(e, (Sprite_X_Position + e->y), e->a); // store as X in OAM data
    smb_write(e, 0x06, e->a); // also save here
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, 0x00, e->a); // set $01 value here (not necessary)
    smb_push_ret(e, 341); goto FirebarCollision; Return_341: // draw fireball part and do collision detection
    smb_set(e, &e->y, (uint8_t)0x05); // load value for short firebars by default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, 0x1f); // are we doing a long firebar?
    if ((!e->c)) goto SetMFbar;
    smb_set(e, &e->y, (uint8_t)0x0b); // otherwise load value for long firebars

SetMFbar: // store maximum value for length of firebars
    smb_write(e, 0xed, e->y);
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, 0x00, e->a); // initialize counter here

DrawFbar: // load high byte of spinstate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xef));
    smb_push_ret(e, 342); goto GetFirebarPosition; Return_342: // get fireball position data depending on firebar part
    smb_push_ret(e, 343); goto DrawFirebar_Collision; Return_343: // position it properly, draw it and do collision detection
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // check which firebar part
    smb_compare(e, e->a, 0x04);
    if ((!e->z)) goto NextFbar;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)DuplicateObj_Offset)); // if we arrive at fifth firebar part,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->y))); // get offset from long firebar and load OAM data offset
    smb_write(e, 0x06, e->a); // using long firebar offset, then store as new one here

NextFbar: // move onto the next firebar part
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_inc(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_compare(e, e->a, smb_read(e, (uint16_t)0xed)); // if we end up at the maximum part, go on and leave
    if ((!e->c)) goto DrawFbar;

SkipFBar:
    goto Return;

//------------------------------------------------------------------------

DrawFirebar_Collision:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x03)); // store mirror data elsewhere
    smb_write(e, 0x05, e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x06)); // load OAM data offset for firebar
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // load horizontal adder we got from position loader
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x05, &tmp); smb_shr(e, p_tmp, 1); } // shift LSB of mirror data
    if (e->c) goto AddHA;
    smb_xor(e, &e->a, (uint8_t)0xff);
    smb_add(e, &e->a, (uint8_t)0x01); // otherwise get two's compliment of horizontal adder

AddHA: // add horizontal coordinate relative to screen to
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos)); // horizontal adder, modified or otherwise
    smb_write(e, (Sprite_X_Position + e->y), e->a); // store as X coordinate here
    smb_write(e, 0x06, e->a); // store here for now, note offset is saved in Y still
    smb_compare(e, e->a, smb_read(e, (uint16_t)Enemy_Rel_XPos)); // compare X coordinate of sprite to original X of firebar
    if (e->c) goto SubtR1;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos));
    e->c = (uint8_t)1; // otherwise subtract sprite X from the
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x06)); // original one and skip this part
    goto ChkFOfs;

SubtR1: // subtract original X from the
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos)); // current sprite X

ChkFOfs: // if difference of coordinates within a certain range,
    smb_compare(e, e->a, 0x59);
    if ((!e->c)) goto VAHandl;
    smb_set(e, &e->a, (uint8_t)0xf8); // otherwise, load offscreen Y coordinate
    if ((!e->z)) goto SetVFbr;

VAHandl: // if vertical relative coordinate offscreen,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_YPos));
    smb_compare(e, e->a, 0xf8); // skip ahead of this part and write into sprite Y coordinate
    if (e->z) goto SetVFbr;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // load vertical adder we got from position loader
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x05, &tmp); smb_shr(e, p_tmp, 1); } // shift LSB of mirror data one more time
    if (e->c) goto AddVA;
    smb_xor(e, &e->a, (uint8_t)0xff);
    smb_add(e, &e->a, (uint8_t)0x01); // otherwise get two's compliment of second part

AddVA: // add vertical coordinate relative to screen to
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_YPos)); // the second data, modified or otherwise

SetVFbr: // store as Y coordinate here
    smb_write(e, (Sprite_Y_Position + e->y), e->a);
    smb_write(e, 0x07, e->a); // also store here for now

FirebarCollision:
    smb_push_ret(e, 344); goto DrawFirebar; Return_344: // run sub here to draw current tile of firebar
    smb_set(e, &e->a, (uint8_t)e->y); // return OAM data offset and save
    smb_pha(e); // to the stack for now
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)StarInvincibleTimer)); // if star mario invincibility timer
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // or master timer controls set
    if ((!e->z)) goto NoColFB;
    smb_write(e, 0x05, e->a); // otherwise initialize counter
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos));
    smb_dec(e, &e->y); // if player's vertical high byte offscreen,
    if ((!e->z)) goto NoColFB;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // get player's vertical position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerSize)); // get player's size
    if ((!e->z)) goto AdjSm;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CrouchingFlag));
    if (e->z) goto BigJp;

AdjSm: // if small or big but crouching, execute this part
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x05, &tmp); smb_inc(e, p_tmp); }
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x05, &tmp); smb_inc(e, p_tmp); } // first increment our counter twice (setting $02 as flag)
    smb_set(e, &e->a, (uint8_t)e->y);
    e->c = (uint8_t)0; // then add 24 pixels to the player's
    smb_add(e, &e->a, (uint8_t)0x18); // vertical coordinate
    smb_set(e, &e->y, (uint8_t)e->a);

BigJp: // get vertical coordinate, altered or otherwise, from Y
    smb_set(e, &e->a, (uint8_t)e->y);

FBCLoop: // subtract vertical position of firebar
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x07)); // from the vertical coordinate of the player
    if ((!e->n)) goto ChkVFBD;
    smb_xor(e, &e->a, (uint8_t)0xff); // skip two's compliment part
    e->c = (uint8_t)0; // otherwise get two's compliment
    smb_add(e, &e->a, (uint8_t)0x01);

ChkVFBD: // if difference => 8 pixels, skip ahead of this part
    smb_compare(e, e->a, 0x08);
    if (e->c) goto Chk2Ofs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x06)); // if firebar on far right on the screen, skip this,
    smb_compare(e, e->a, 0xf0); // because, really, what's the point?
    if (e->c) goto Chk2Ofs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Sprite_X_Position + 4))); // get OAM X coordinate for sprite #1
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x04); // add four pixels
    smb_write(e, 0x04, e->a); // store here
    e->c = (uint8_t)1; // subtract horizontal coordinate of firebar
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x06)); // from the X coordinate of player's sprite 1
    if ((!e->n)) goto ChkFBCl;
    smb_xor(e, &e->a, (uint8_t)0xff); // skip two's compliment part
    e->c = (uint8_t)0; // otherwise get two's compliment
    smb_add(e, &e->a, (uint8_t)0x01);

ChkFBCl: // if difference < 8 pixels, collision, thus branch
    smb_compare(e, e->a, 0x08);
    if ((!e->c)) goto ChgSDir;

Chk2Ofs: // if value of $02 was set earlier for whatever reason,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x05));
    smb_compare(e, e->a, 0x02); // branch to increment OAM offset and leave, no collision
    if (e->z) goto NoColFB;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x05)); // otherwise get temp here and use as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarYPos + e->y))); // add value loaded with offset to player's vertical coordinate
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x05, &tmp); smb_inc(e, p_tmp); } // then increment temp and jump back
    goto FBCLoop;

ChgSDir: // set movement direction by default
    smb_set(e, &e->x, (uint8_t)0x01);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x04)); // if OAM X coordinate of player's sprite 1
    smb_compare(e, e->a, smb_read(e, (uint16_t)0x06)); // is greater than horizontal coordinate of firebar
    if (e->c) goto SetSDir;
    smb_inc(e, &e->x); // otherwise increment it

SetSDir: // store movement direction here
    smb_write(e, Enemy_MovingDir, e->x);
    smb_set(e, &e->x, (uint8_t)0x00);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // save value written to $00 to stack
    smb_pha(e);
    smb_push_ret(e, 345); goto InjurePlayer; Return_345: // perform sub to hurt or kill player
    smb_pla(e);
    smb_write(e, 0x00, e->a); // get value of $00 from stack

NoColFB: // get OAM data offset
    smb_pla(e);
    e->c = (uint8_t)0; // add four to it and save
    smb_add(e, &e->a, (uint8_t)0x04);
    smb_write(e, 0x06, e->a);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object buffer offset and leave
    goto Return;

//------------------------------------------------------------------------

GetFirebarPosition:
    smb_pha(e); // save high byte of spinstate to the stack
    smb_and(e, &e->a, (uint8_t)0b00001111); // mask out low nybble
    smb_compare(e, e->a, 0x09);
    if ((!e->c)) goto GetHAdder;
    smb_xor(e, &e->a, (uint8_t)0b00001111); // otherwise get two's compliment to oscillate
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x01);

GetHAdder: // store result, modified or not, here
    smb_write(e, 0x01, e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x00)); // load number of firebar ball where we're at
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarTblOffsets + e->y))); // load offset to firebar position data
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // add oscillated high byte of spinstate
    smb_set(e, &e->y, (uint8_t)e->a); // to offset here and use as new offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarPosLookupTbl + e->y))); // get data here and store as horizontal adder
    smb_write(e, 0x01, e->a);
    smb_pla(e); // pull whatever was in A from the stack
    smb_pha(e); // save it again because we still need it
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // add eight this time, to get vertical adder
    smb_and(e, &e->a, (uint8_t)0b00001111); // mask out high nybble
    smb_compare(e, e->a, 0x09); // if lower than $09, branch ahead
    if ((!e->c)) goto GetVAdder;
    smb_xor(e, &e->a, (uint8_t)0b00001111); // otherwise get two's compliment
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x01);

GetVAdder: // store result here
    smb_write(e, 0x02, e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarTblOffsets + e->y))); // load offset to firebar position data again
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // this time add value in $02 to offset here and use as offset
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarPosLookupTbl + e->y))); // get data here and store as vertica adder
    smb_write(e, 0x02, e->a);
    smb_pla(e); // pull out whatever was in A one last time
    smb_shr(e, &e->a, 1); // divide by eight or shift three to the right
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_set(e, &e->y, (uint8_t)e->a); // use as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarMirrorData + e->y))); // load mirroring data here
    smb_write(e, 0x03, e->a); // store
    goto Return;

//------------------------------------------------------------------------

MoveFlyingCheepCheep:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // check cheep-cheep's enemy state
    smb_and(e, &e->a, (uint8_t)0b00100000); // for d5 set
    if (e->z) goto FlyCC;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (Enemy_SprAttrib + e->x), e->a); // otherwise clear sprite attributes
    goto MoveJ_EnemyVertically; // and jump to move defeated cheep-cheep downwards

FlyCC: // move cheep-cheep horizontally based on speed and force
    smb_push_ret(e, 346); goto MoveEnemyHorizontally; Return_346:
    smb_set(e, &e->y, (uint8_t)0x0d); // set vertical movement amount
    smb_set(e, &e->a, (uint8_t)0x05); // set maximum speed
    smb_push_ret(e, 347); goto SetXMoveAmt; Return_347: // branch to impose gravity on flying cheep-cheep
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_MoveForce + e->x)));
    smb_shr(e, &e->a, 1); // get vertical movement force and
    smb_shr(e, &e->a, 1); // move high nybble to low
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_set(e, &e->y, (uint8_t)e->a); // save as offset (note this tends to go into reach of code)
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get vertical position
    e->c = (uint8_t)1; // subtract pseudorandom value based on offset from position
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PRandomSubtracter + e->y)));
    if ((!e->n)) goto AddCCF;
    smb_xor(e, &e->a, (uint8_t)0xff);
    e->c = (uint8_t)0; // otherwise get two's compliment
    smb_add(e, &e->a, (uint8_t)0x01);

AddCCF: // if result or two's compliment greater than eight,
    smb_compare(e, e->a, 0x08);
    if (e->c) goto BPGet;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_MoveForce + e->x)));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x10); // otherwise add to it
    smb_write(e, (Enemy_Y_MoveForce + e->x), e->a);
    smb_shr(e, &e->a, 1); // move high nybble to low again
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_set(e, &e->y, (uint8_t)e->a);

BPGet: // load bg priority data and store (this is very likely
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FlyCCBPriority + e->y)));
    smb_write(e, (Enemy_SprAttrib + e->x), e->a); // broken or residual code, value is overwritten before
    goto Return; // drawing it next frame), then leave

//------------------------------------------------------------------------

MoveLakitu:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // check lakitu's enemy state
    smb_and(e, &e->a, (uint8_t)0b00100000); // for d5 set
    if (e->z) goto ChkLS;
    goto MoveD_EnemyVertically; // otherwise jump to move defeated lakitu downwards

ChkLS: // if lakitu's enemy state not set at all,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    if (e->z) goto Fr12S;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (LakituMoveDirection + e->x), e->a); // otherwise initialize moving direction to move to left
    smb_write(e, EnemyFrenzyBuffer, e->a); // initialize frenzy buffer
    smb_set(e, &e->a, (uint8_t)0x10);
    if ((!e->z)) goto SetLSpd;

Fr12S:
    smb_set(e, &e->a, (uint8_t)Spiny);
    smb_write(e, EnemyFrenzyBuffer, e->a); // set spiny identifier in frenzy buffer
    smb_set(e, &e->y, (uint8_t)0x02);

LdLDa: // load values
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(LakituDiffAdj + e->y)));
    smb_write(e, (0x0001 + e->y), e->a); // store in zero page
    smb_dec(e, &e->y);
    if ((!e->n)) goto LdLDa;
    smb_push_ret(e, 348); goto PlayerLakituDiff; Return_348: // execute sub to set speed and create spinys

SetLSpd: // set movement speed returned from sub
    smb_write(e, (LakituMoveSpeed + e->x), e->a);
    smb_set(e, &e->y, (uint8_t)0x01); // set moving direction to right by default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(LakituMoveDirection + e->x)));
    smb_and(e, &e->a, (uint8_t)0x01); // get LSB of moving direction
    if ((!e->z)) goto SetLMov;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(LakituMoveSpeed + e->x)));
    smb_xor(e, &e->a, (uint8_t)0xff); // get two's compliment of moving speed
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x01);
    smb_write(e, (LakituMoveSpeed + e->x), e->a); // store as new moving speed
    smb_inc(e, &e->y); // increment moving direction to left

SetLMov: // store moving direction
    smb_write(e, (Enemy_MovingDir + e->x), e->y);
    goto MoveEnemyHorizontally; // move lakitu horizontally

PlayerLakituDiff:
    smb_set(e, &e->y, (uint8_t)0x00); // set Y for default value
    smb_push_ret(e, 349); goto PlayerEnemyDiff; Return_349: // get horizontal difference between enemy and player
    if ((!e->n)) goto ChkLakDif;
    smb_inc(e, &e->y); // increment Y for left of player
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_xor(e, &e->a, (uint8_t)0xff); // get two's compliment of low byte of horizontal difference
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x01); // store two's compliment as horizontal difference
    smb_write(e, 0x00, e->a);

ChkLakDif: // get low byte of horizontal difference
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_compare(e, e->a, 0x3c); // if within a certain distance of player, branch
    if ((!e->c)) goto ChkPSpeed;
    smb_set(e, &e->a, (uint8_t)0x3c); // otherwise set maximum distance
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check if lakitu is in our current enemy slot
    smb_compare(e, e->a, Lakitu);
    if ((!e->z)) goto ChkPSpeed;
    smb_set(e, &e->a, (uint8_t)e->y); // compare contents of Y, now in A
    smb_compare(e, e->a, smb_read(e, (uint16_t)(LakituMoveDirection + e->x))); // to what is being used as horizontal movement direction
    if (e->z) goto ChkPSpeed;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(LakituMoveDirection + e->x))); // if moving to the left beyond maximum distance,
    if (e->z) goto SetLMovD;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(LakituMoveSpeed + e->x), &tmp); smb_dec(e, p_tmp); } // decrement horizontal speed
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(LakituMoveSpeed + e->x))); // if horizontal speed not yet at zero, branch to leave
    if ((!e->z)) goto ExMoveLak;

SetLMovD: // set horizontal direction depending on horizontal
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_write(e, (LakituMoveDirection + e->x), e->a); // difference between enemy and player if necessary

ChkPSpeed:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_and(e, &e->a, (uint8_t)0b00111100); // mask out all but four bits in the middle
    smb_shr(e, &e->a, 1); // divide masked difference by four
    smb_shr(e, &e->a, 1);
    smb_write(e, 0x00, e->a); // store as new value
    smb_set(e, &e->y, (uint8_t)0x00); // init offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Speed));
    if (e->z) goto SubDifAdj;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScrollAmount));
    if (e->z) goto SubDifAdj;
    smb_inc(e, &e->y); // otherwise increment offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Speed));
    smb_compare(e, e->a, 0x19); // if player not running, branch
    if ((!e->c)) goto ChkSpinyO;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScrollAmount));
    smb_compare(e, e->a, 0x02); // if scroll speed below a certain amount, branch
    if ((!e->c)) goto ChkSpinyO;
    smb_inc(e, &e->y); // otherwise increment once more

ChkSpinyO: // check for spiny object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, Spiny);
    if ((!e->z)) goto ChkEmySpd;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Speed)); // if player not moving, skip this part
    if ((!e->z)) goto SubDifAdj;

ChkEmySpd: // check vertical speed
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Speed + e->x)));
    if ((!e->z)) goto SubDifAdj;
    smb_set(e, &e->y, (uint8_t)0x00); // otherwise reinit offset

SubDifAdj: // get one of three saved values from earlier
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(0x0001 + e->y)));
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x00)); // get saved horizontal difference

SPixelLak: // subtract one for each pixel of horizontal difference
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x01); // from one of three saved values
    smb_dec(e, &e->y);
    if ((!e->n)) goto SPixelLak;

ExMoveLak: // leave!!!
    goto Return;

//------------------------------------------------------------------------

BridgeCollapse:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)BowserFront_Offset)); // get enemy offset for bowser
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check enemy object identifier for bowser
    smb_compare(e, e->a, Bowser); // if not found, branch ahead,
    if ((!e->z)) goto SetM2;
    smb_write(e, ObjectOffset, e->x); // store as enemy offset here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // if bowser in normal state, skip all of this
    if (e->z) goto RemoveBridge;
    smb_and(e, &e->a, (uint8_t)0b01000000); // if bowser's state has d6 clear, skip to silence music
    if (e->z) goto SetM2;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // check bowser's vertical coordinate
    smb_compare(e, e->a, 0xe0); // if bowser not yet low enough, skip this part ahead
    if ((!e->c)) goto MoveD_Bowser;

SetM2: // silence music
    smb_set(e, &e->a, (uint8_t)Silence);
    smb_write(e, EventMusicQueue, e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)OperMode_Task, &tmp); smb_inc(e, p_tmp); } // move onto next secondary mode in autoctrl mode
    goto KillAllEnemies; // jump to empty all enemy slots and then leave

MoveD_Bowser:
    smb_push_ret(e, 350); goto MoveEnemySlowVert; Return_350: // do a sub to move bowser downwards
    goto BowserGfxHandler; // jump to draw bowser's front and rear, then leave

RemoveBridge:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)BowserFeetCounter, &tmp); smb_dec(e, p_tmp); } // decrement timer to control bowser's feet
    if ((!e->z)) goto NoBFall;
    smb_set(e, &e->a, (uint8_t)0x04);
    smb_write(e, BowserFeetCounter, e->a); // otherwise, set timer now
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserBodyControls));
    smb_xor(e, &e->a, (uint8_t)0x01); // invert bit to control bowser's feet
    smb_write(e, BowserBodyControls, e->a);
    smb_set(e, &e->a, (uint8_t)0x22); // put high byte of name table address here for now
    smb_write(e, 0x05, e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)BridgeCollapseOffset)); // get bridge collapse offset here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BridgeCollapseData + e->y))); // load low byte of name table address and store here
    smb_write(e, 0x04, e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset)); // increment vram buffer offset
    smb_inc(e, &e->y);
    smb_set(e, &e->x, (uint8_t)0x0c); // set offset for tile data for sub to draw blank metatile
    smb_push_ret(e, 351); goto RemBridge; Return_351: // do sub here to remove bowser's bridge metatiles
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy offset
    smb_push_ret(e, 352); goto MoveVOffset; Return_352: // set new vram buffer offset
    smb_set(e, &e->a, (uint8_t)Sfx_Blast); // load the fireworks/gunfire sound into the square 2 sfx
    smb_write(e, Square2SoundQueue, e->a); // queue while at the same time loading the brick
    smb_set(e, &e->a, (uint8_t)Sfx_BrickShatter); // shatter sound into the noise sfx queue thus
    smb_write(e, NoiseSoundQueue, e->a); // producing the unique sound of the bridge collapsing
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)BridgeCollapseOffset, &tmp); smb_inc(e, p_tmp); } // increment bridge collapse offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BridgeCollapseOffset));
    smb_compare(e, e->a, 0x0f); // if bridge collapse offset has not yet reached
    if ((!e->z)) goto NoBFall;
    smb_push_ret(e, 353); goto InitVStf; Return_353: // initialize whatever vertical speed bowser has
    smb_set(e, &e->a, (uint8_t)0b01000000);
    smb_write(e, (Enemy_State + e->x), e->a); // set bowser's state to one of defeated states (d6 set)
    smb_set(e, &e->a, (uint8_t)Sfx_BowserFall);
    smb_write(e, Square2SoundQueue, e->a); // play bowser defeat sound

NoBFall: // jump to code that draws bowser
    goto BowserGfxHandler;

RunBowser:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // if d5 in enemy state is not set
    smb_and(e, &e->a, (uint8_t)0b00100000); // then branch elsewhere to run bowser
    if (e->z) goto BowserControl;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // otherwise check vertical position
    smb_compare(e, e->a, 0xe0); // if above a certain point, branch to move defeated bowser
    if ((!e->c)) goto MoveD_Bowser;

KillAllEnemies:
    smb_set(e, &e->x, (uint8_t)0x04); // start with last enemy slot

KillLoop: // branch to kill enemy objects
    smb_push_ret(e, 354); goto EraseEnemyObject; Return_354:
    smb_dec(e, &e->x); // move onto next enemy slot
    if ((!e->n)) goto KillLoop;
    smb_write(e, EnemyFrenzyBuffer, e->a); // empty frenzy buffer
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object offset and leave
    goto Return;

//------------------------------------------------------------------------

BowserControl:
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, EnemyFrenzyBuffer, e->a); // empty frenzy buffer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if master timer control not set,
    if (e->z) goto ChkMouth;
    goto SkipToFB; // otherwise, jump over a bunch of code

ChkMouth: // check bowser's mouth
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserBodyControls));
    if ((!e->n)) goto FeetTmr;
    goto HammerChk; // otherwise skip a whole section starting here

FeetTmr: // decrement timer to control bowser's feet
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)BowserFeetCounter, &tmp); smb_dec(e, p_tmp); }
    if ((!e->z)) goto ResetMDr;
    smb_set(e, &e->a, (uint8_t)0x20); // otherwise, reset timer
    smb_write(e, BowserFeetCounter, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserBodyControls)); // and invert bit used
    smb_xor(e, &e->a, (uint8_t)0b00000001); // to control bowser's feet
    smb_write(e, BowserBodyControls, e->a);

ResetMDr: // check frame counter
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b00001111); // if not on every sixteenth frame, skip
    if ((!e->z)) goto B_FaceP;
    smb_set(e, &e->a, (uint8_t)0x02); // otherwise reset moving/facing direction every
    smb_write(e, (Enemy_MovingDir + e->x), e->a); // sixteen frames

B_FaceP: // if timer set here expired,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyFrameTimer + e->x)));
    if (e->z) goto GetPRCmp;
    smb_push_ret(e, 355); goto PlayerEnemyDiff; Return_355: // get horizontal difference between player and bowser,
    if ((!e->n)) goto GetPRCmp;
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_MovingDir + e->x), e->a); // set bowser to move and face to the right
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, BowserMovementSpeed, e->a); // set movement speed
    smb_set(e, &e->a, (uint8_t)0x20);
    smb_write(e, (EnemyFrameTimer + e->x), e->a); // set timer here
    smb_write(e, BowserFireBreathTimer, e->a); // set timer used for bowser's flame
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x)));
    smb_compare(e, e->a, 0xc8); // if bowser to the right past a certain point,
    if (e->c) goto HammerChk;

GetPRCmp: // get frame counter
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b00000011);
    if ((!e->z)) goto HammerChk;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x)));
    smb_compare(e, e->a, smb_read(e, (uint16_t)BowserOrigXPos)); // if bowser not at original horizontal position,
    if ((!e->z)) goto GetDToO;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PseudoRandomBitReg + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00000011); // get pseudorandom offset
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PRandomRange + e->y))); // load value using pseudorandom offset
    smb_write(e, MaxRangeFromOrigin, e->a); // and store here

GetDToO:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x)));
    e->c = (uint8_t)0; // add movement speed to bowser's horizontal
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserMovementSpeed)); // coordinate and save as new horizontal position
    smb_write(e, (Enemy_X_Position + e->x), e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_MovingDir + e->x)));
    smb_compare(e, e->y, 0x01); // if bowser moving and facing to the right, skip ahead
    if (e->z) goto HammerChk;
    smb_set(e, &e->y, (uint8_t)0xff); // set default movement speed here (move left)
    e->c = (uint8_t)1; // get difference of current vs. original
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserOrigXPos)); // horizontal position
    if ((!e->n)) goto CompDToO;
    smb_xor(e, &e->a, (uint8_t)0xff);
    e->c = (uint8_t)0; // get two's compliment
    smb_add(e, &e->a, (uint8_t)0x01);
    smb_set(e, &e->y, (uint8_t)0x01); // set alternate movement speed here (move right)

CompDToO: // compare difference with pseudorandom value
    smb_compare(e, e->a, smb_read(e, (uint16_t)MaxRangeFromOrigin));
    if ((!e->c)) goto HammerChk;
    smb_write(e, BowserMovementSpeed, e->y); // otherwise change bowser's movement speed

HammerChk: // if timer set here not expired yet, skip ahead to
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyFrameTimer + e->x)));
    if ((!e->z)) goto MakeBJump;
    smb_push_ret(e, 356); goto MoveEnemySlowVert; Return_356: // otherwise start by moving bowser downwards
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // check world number
    smb_compare(e, e->a, World6);
    if ((!e->c)) goto SetHmrTmr;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b00000011); // check to see if it's time to execute sub
    if ((!e->z)) goto SetHmrTmr;
    smb_push_ret(e, 357); goto SpawnHammerObj; Return_357: // execute sub on every fourth frame to spawn misc object (hammer)

SetHmrTmr: // get current vertical position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    smb_compare(e, e->a, 0x80); // if still above a certain point
    if ((!e->c)) goto ChkFireB;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PseudoRandomBitReg + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00000011); // get pseudorandom offset
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PRandomRange + e->y))); // get value using pseudorandom offset
    smb_write(e, (EnemyFrameTimer + e->x), e->a); // set for timer here

SkipToFB: // jump to execute flames code
    goto ChkFireB;

MakeBJump: // if timer not yet about to expire,
    smb_compare(e, e->a, 0x01);
    if ((!e->z)) goto ChkFireB;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_Y_Position + e->x), &tmp); smb_dec(e, p_tmp); } // otherwise decrement vertical coordinate
    smb_push_ret(e, 358); goto InitVStf; Return_358: // initialize movement amount
    smb_set(e, &e->a, (uint8_t)0xfe);
    smb_write(e, (Enemy_Y_Speed + e->x), e->a); // set vertical speed to move bowser upwards

ChkFireB: // check world number here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber));
    smb_compare(e, e->a, World8); // world 8?
    if (e->z) goto SpawnFBr;
    smb_compare(e, e->a, World6); // world 6-7?
    if (e->c) goto BowserGfxHandler;

SpawnFBr: // check timer here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserFireBreathTimer));
    if ((!e->z)) goto BowserGfxHandler;
    smb_set(e, &e->a, (uint8_t)0x20);
    smb_write(e, BowserFireBreathTimer, e->a); // set timer here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserBodyControls));
    smb_xor(e, &e->a, (uint8_t)0b10000000); // invert bowser's mouth bit to open
    smb_write(e, BowserBodyControls, e->a); // and close bowser's mouth
    if (e->n) goto ChkFireB;
    smb_push_ret(e, 359); goto SetFlameTimer; Return_359: // get timing for bowser's flame
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode));
    if (e->z) goto SetFBTmr;
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x10); // otherwise subtract from value in A

SetFBTmr: // set value as timer here
    smb_write(e, BowserFireBreathTimer, e->a);
    smb_set(e, &e->a, (uint8_t)BowserFlame); // put bowser's flame identifier
    smb_write(e, EnemyFrenzyBuffer, e->a); // in enemy frenzy buffer

BowserGfxHandler:
    smb_push_ret(e, 360); goto ProcessBowserHalf; Return_360: // do a sub here to process bowser's front
    smb_set(e, &e->y, (uint8_t)0x10); // load default value here to position bowser's rear
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_MovingDir + e->x))); // check moving direction
    smb_shr(e, &e->a, 1);
    if ((!e->c)) goto CopyFToR;
    smb_set(e, &e->y, (uint8_t)0xf0); // otherwise load alternate positioning value here

CopyFToR: // move bowser's rear object position value to A
    smb_set(e, &e->a, (uint8_t)e->y);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x))); // add to bowser's front object horizontal coordinate
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)DuplicateObj_Offset)); // get bowser's rear object offset
    smb_write(e, (Enemy_X_Position + e->y), e->a); // store A as bowser's rear horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    e->c = (uint8_t)0; // add eight pixels to bowser's front object
    smb_add(e, &e->a, (uint8_t)0x08); // vertical coordinate and store as vertical coordinate
    smb_write(e, (Enemy_Y_Position + e->y), e->a); // for bowser's rear
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_write(e, (Enemy_State + e->y), e->a); // copy enemy state directly from front to rear
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_MovingDir + e->x)));
    smb_write(e, (Enemy_MovingDir + e->y), e->a); // copy moving direction also
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // save enemy object offset of front to stack
    smb_pha(e);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)DuplicateObj_Offset)); // put enemy object offset of rear as current
    smb_write(e, ObjectOffset, e->x);
    smb_set(e, &e->a, (uint8_t)Bowser); // set bowser's enemy identifier
    smb_write(e, (Enemy_ID + e->x), e->a); // store in bowser's rear object
    smb_push_ret(e, 361); goto ProcessBowserHalf; Return_361: // do a sub here to process bowser's rear
    smb_pla(e);
    smb_write(e, ObjectOffset, e->a); // get original enemy object offset
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)0x00); // nullify bowser's front/rear graphics flag
    smb_write(e, BowserGfxFlag, e->a);

ExBGfxH: // leave!
    goto Return;

//------------------------------------------------------------------------

ProcessBowserHalf:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)BowserGfxFlag, &tmp); smb_inc(e, p_tmp); } // increment bowser's graphics flag, then run subroutines
    smb_push_ret(e, 362); goto RunRetainerObj; Return_362: // to get offscreen bits, relative position and draw bowser (finally!)
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    if ((!e->z)) goto ExBGfxH;
    smb_set(e, &e->a, (uint8_t)0x0a);
    smb_write(e, (Enemy_BoundBoxCtrl + e->x), e->a); // set bounding box size control
    smb_push_ret(e, 363); goto GetEnemyBoundBox; Return_363: // get bounding box coordinates
    goto PlayerEnemyCollision; // do player-to-enemy collision detection

SetFlameTimer:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)BowserFlameTimerCtrl)); // load counter as offset
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)BowserFlameTimerCtrl, &tmp); smb_inc(e, p_tmp); } // increment
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserFlameTimerCtrl)); // mask out all but 3 LSB
    smb_and(e, &e->a, (uint8_t)0b00000111); // to keep in range of 0-7
    smb_write(e, BowserFlameTimerCtrl, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FlameTimerData + e->y))); // load value to be used then leave

ExFl:
    goto Return;

//------------------------------------------------------------------------

ProcBowserFlame:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if master timer control flag set,
    if ((!e->z)) goto SetGfxF;
    smb_set(e, &e->a, (uint8_t)0x40); // load default movement force
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode));
    if (e->z) goto SFlmX;
    smb_set(e, &e->a, (uint8_t)0x60); // otherwise load alternate movement force to go faster

SFlmX: // store value here
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_MoveForce + e->x)));
    e->c = (uint8_t)1; // subtract value from movement force
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_write(e, (Enemy_X_MoveForce + e->x), e->a); // save new value
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x)));
    smb_sub(e, &e->a, (uint8_t)0x01); // subtract one from horizontal position to move
    smb_write(e, (Enemy_X_Position + e->x), e->a); // to the left
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->x)));
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow from page location
    smb_write(e, (Enemy_PageLoc + e->x), e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(BowserFlamePRandomOfs + e->x))); // get some value here and use as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // load vertical coordinate
    smb_compare(e, e->a, smb_read(e, (uint16_t)(FlameYPosData + e->y))); // compare against coordinate data using $0417,x as offset
    if (e->z) goto SetGfxF;
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_MoveForce + e->x))); // otherwise add value here to coordinate and store
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // as new vertical coordinate

SetGfxF: // get new relative coordinates
    smb_push_ret(e, 364); goto RelativeEnemyPosition; Return_364:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // if bowser's flame not in normal state,
    if ((!e->z)) goto ExFl;
    smb_set(e, &e->a, (uint8_t)0x51); // otherwise, continue
    smb_write(e, 0x00, e->a); // write first tile number
    smb_set(e, &e->y, (uint8_t)0x02); // load attributes without vertical flip by default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b00000010); // invert vertical flip bit every 2 frames
    if (e->z) goto FlmeAt;
    smb_set(e, &e->y, (uint8_t)0x82); // otherwise write value with vertical flip bit set

FlmeAt: // set bowser's flame sprite attributes here
    smb_write(e, 0x01, e->y);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x))); // get OAM data offset
    smb_set(e, &e->x, (uint8_t)0x00);

DrawFlameLoop:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_YPos)); // get Y relative coordinate of current enemy object
    smb_write(e, (Sprite_Y_Position + e->y), e->a); // write into Y coordinate of OAM data
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_write(e, (Sprite_Tilenumber + e->y), e->a); // write current tile number into OAM data
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_inc(e, p_tmp); } // increment tile number to draw more bowser's flame
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01));
    smb_write(e, (Sprite_Attributes + e->y), e->a); // write saved attributes into OAM data
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos));
    smb_write(e, (Sprite_X_Position + e->y), e->a); // write X relative coordinate of current enemy object
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08);
    smb_write(e, Enemy_Rel_XPos, e->a); // then add eight to it and store
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_inc(e, &e->y); // increment Y four times to move onto the next OAM
    smb_inc(e, &e->x); // move onto the next OAM, and branch if three
    smb_compare(e, e->x, 0x03); // have not yet been done
    if ((!e->c)) goto DrawFlameLoop;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // reload original enemy offset
    smb_push_ret(e, 365); goto GetEnemyOffscreenBits; Return_365: // get offscreen information
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x))); // get OAM data offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_OffscreenBits)); // get enemy object offscreen bits
    smb_shr(e, &e->a, 1); // move d0 to carry and result to stack
    smb_pha(e);
    if ((!e->c)) goto M3FOfs;
    smb_set(e, &e->a, (uint8_t)0xf8); // otherwise move sprite offscreen, this part likely
    smb_write(e, ((Sprite_Y_Position + 12) + e->y), e->a); // residual since flame is only made of three sprites

M3FOfs: // get bits from stack
    smb_pla(e);
    smb_shr(e, &e->a, 1); // move d1 to carry and move bits back to stack
    smb_pha(e);
    if ((!e->c)) goto M2FOfs;
    smb_set(e, &e->a, (uint8_t)0xf8); // otherwise move third sprite offscreen
    smb_write(e, ((Sprite_Y_Position + 8) + e->y), e->a);

M2FOfs: // get bits from stack again
    smb_pla(e);
    smb_shr(e, &e->a, 1); // move d2 to carry and move bits back to stack again
    smb_pha(e);
    if ((!e->c)) goto M1FOfs;
    smb_set(e, &e->a, (uint8_t)0xf8); // otherwise move second sprite offscreen
    smb_write(e, ((Sprite_Y_Position + 4) + e->y), e->a);

M1FOfs: // get bits from stack one last time
    smb_pla(e);
    smb_shr(e, &e->a, 1); // move d3 to carry
    if ((!e->c)) goto ExFlmeD;
    smb_set(e, &e->a, (uint8_t)0xf8);
    smb_write(e, (Sprite_Y_Position + e->y), e->a); // otherwise move first sprite offscreen

ExFlmeD: // leave
    goto Return;

//------------------------------------------------------------------------

RunFireworks:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(ExplosionTimerCounter + e->x), &tmp); smb_dec(e, p_tmp); } // decrement explosion timing counter here
    if ((!e->z)) goto SetupExpl;
    smb_set(e, &e->a, (uint8_t)0x08);
    smb_write(e, (ExplosionTimerCounter + e->x), e->a); // reset counter
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(ExplosionGfxCounter + e->x), &tmp); smb_inc(e, p_tmp); } // increment explosion graphics counter
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ExplosionGfxCounter + e->x)));
    smb_compare(e, e->a, 0x03); // check explosion graphics counter
    if (e->c) goto FireworksSoundScore;

SetupExpl: // get relative coordinates of explosion
    smb_push_ret(e, 366); goto RelativeEnemyPosition; Return_366:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_YPos)); // copy relative coordinates
    smb_write(e, Fireball_Rel_YPos, e->a); // from the enemy object to the fireball object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos)); // first vertical, then horizontal
    smb_write(e, Fireball_Rel_XPos, e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x))); // get OAM data offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ExplosionGfxCounter + e->x))); // get explosion graphics counter
    smb_push_ret(e, 367); goto DrawExplosion_Fireworks; Return_367: // do a sub to draw the explosion then leave
    goto Return;

//------------------------------------------------------------------------

FireworksSoundScore:
    smb_set(e, &e->a, (uint8_t)0x00); // disable enemy buffer flag
    smb_write(e, (Enemy_Flag + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)Sfx_Blast); // play fireworks/gunfire sound
    smb_write(e, Square2SoundQueue, e->a);
    smb_set(e, &e->a, (uint8_t)0x05); // set part of score modifier for 500 points
    smb_write(e, (DigitModifier + 4), e->a);
    goto EndAreaPoints; // jump to award points accordingly then leave

RunStarFlagObj:
    smb_set(e, &e->a, (uint8_t)0x00); // initialize enemy frenzy buffer
    smb_write(e, EnemyFrenzyBuffer, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)StarFlagTaskControl)); // check star flag object task number here
    smb_compare(e, e->a, 0x05); // if greater than 5, branch to exit
    if (e->c) goto StarFlagExit;
    switch (e->a)
    {
    case 0:
        goto StarFlagExit;
    case 1:
        goto GameTimerFireworks;
    case 2:
        goto AwardGameTimerPoints;
    case 3:
        goto RaiseFlagSetoffFWorks;
    case 4:
        goto DelayToAreaEnd;
    } // otherwise jump to appropriate sub

GameTimerFireworks:
    smb_set(e, &e->y, (uint8_t)0x05); // set default state for star flag object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(GameTimerDisplay + 2))); // get game timer's last digit
    smb_compare(e, e->a, 0x01);
    if (e->z) goto SetFWC;
    smb_set(e, &e->y, (uint8_t)0x03); // otherwise load new value for state
    smb_compare(e, e->a, 0x03);
    if (e->z) goto SetFWC;
    smb_set(e, &e->y, (uint8_t)0x00); // otherwise load one more potential value for state
    smb_compare(e, e->a, 0x06);
    if (e->z) goto SetFWC;
    smb_set(e, &e->a, (uint8_t)0xff); // otherwise set value for no fireworks

SetFWC: // set fireworks counter here
    smb_write(e, FireworksCounter, e->a);
    smb_write(e, (Enemy_State + e->x), e->y); // set whatever state we have in star flag object

IncrementSFTask1:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)StarFlagTaskControl, &tmp); smb_inc(e, p_tmp); } // increment star flag object task number

StarFlagExit:
    goto Return; // leave

//------------------------------------------------------------------------

AwardGameTimerPoints:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameTimerDisplay)); // check all game timer digits for any intervals left
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(GameTimerDisplay + 1)));
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(GameTimerDisplay + 2)));
    if (e->z) goto IncrementSFTask1;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b00000100); // check frame counter for d2 set (skip ahead
    if (e->z) goto NoTTick;
    smb_set(e, &e->a, (uint8_t)Sfx_TimerTick);
    smb_write(e, Square2SoundQueue, e->a); // load timer tick sound

NoTTick: // set offset here to subtract from game timer's last digit
    smb_set(e, &e->y, (uint8_t)0x23);
    smb_set(e, &e->a, (uint8_t)0xff); // set adder here to $ff, or -1, to subtract one
    smb_write(e, (DigitModifier + 5), e->a); // from the last digit of the game timer
    smb_push_ret(e, 368); goto DigitsMathRoutine; Return_368: // subtract digit
    smb_set(e, &e->a, (uint8_t)0x05); // set now to add 50 points
    smb_write(e, (DigitModifier + 5), e->a); // per game timer interval subtracted

EndAreaPoints:
    smb_set(e, &e->y, (uint8_t)0x0b); // load offset for mario's score by default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPlayer)); // check player on the screen
    if (e->z) goto ELPGive;
    smb_set(e, &e->y, (uint8_t)0x11); // otherwise load offset for luigi's score

ELPGive: // award 50 points per game timer interval
    smb_push_ret(e, 369); goto DigitsMathRoutine; Return_369:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CurrentPlayer)); // get player on the screen (or 500 points per
    smb_shl(e, &e->a, 1); // fireworks explosion if branched here from there)
    smb_shl(e, &e->a, 1); // shift to high nybble
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_or(e, &e->a, (uint8_t)0b00000100); // add four to set nybble for game timer
    goto UpdateNumber; // jump to print the new score and game timer

RaiseFlagSetoffFWorks:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // check star flag's vertical position
    smb_compare(e, e->a, 0x72); // against preset value
    if ((!e->c)) goto SetoffF;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_Y_Position + e->x), &tmp); smb_dec(e, p_tmp); } // otherwise, raise star flag by one pixel
    goto DrawStarFlag; // and skip this part here

SetoffF: // check fireworks counter
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FireworksCounter));
    if (e->z) goto DrawFlagSetTimer;
    if (e->n) goto DrawFlagSetTimer;
    smb_set(e, &e->a, (uint8_t)Fireworks);
    smb_write(e, EnemyFrenzyBuffer, e->a); // otherwise set fireworks object in frenzy queue

DrawStarFlag:
    smb_push_ret(e, 370); goto RelativeEnemyPosition; Return_370: // get relative coordinates of star flag
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x))); // get OAM data offset
    smb_set(e, &e->x, (uint8_t)0x03); // do four sprites

DSFLoop: // get relative vertical coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_YPos));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(StarFlagYPosAdder + e->x))); // add Y coordinate adder data
    smb_write(e, (Sprite_Y_Position + e->y), e->a); // store as Y coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(StarFlagTileData + e->x))); // get tile number
    smb_write(e, (Sprite_Tilenumber + e->y), e->a); // store as tile number
    smb_set(e, &e->a, (uint8_t)0x22); // set palette and background priority bits
    smb_write(e, (Sprite_Attributes + e->y), e->a); // store as attributes
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos)); // get relative horizontal coordinate
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(StarFlagXPosAdder + e->x))); // add X coordinate adder data
    smb_write(e, (Sprite_X_Position + e->y), e->a); // store as X coordinate
    smb_inc(e, &e->y);
    smb_inc(e, &e->y); // increment OAM data offset four bytes
    smb_inc(e, &e->y); // for next sprite
    smb_inc(e, &e->y);
    smb_dec(e, &e->x); // move onto next sprite
    if ((!e->n)) goto DSFLoop;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object offset and leave
    goto Return;

//------------------------------------------------------------------------

DrawFlagSetTimer:
    smb_push_ret(e, 371); goto DrawStarFlag; Return_371: // do sub to draw star flag
    smb_set(e, &e->a, (uint8_t)0x06);
    smb_write(e, (EnemyIntervalTimer + e->x), e->a); // set interval timer here

IncrementSFTask2:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)StarFlagTaskControl, &tmp); smb_inc(e, p_tmp); } // move onto next task
    goto Return;

//------------------------------------------------------------------------

DelayToAreaEnd:
    smb_push_ret(e, 372); goto DrawStarFlag; Return_372: // do sub to draw star flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyIntervalTimer + e->x))); // if interval timer set in previous task
    if ((!e->z)) goto StarFlagExit2;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EventMusicBuffer)); // if event music buffer empty,
    if (e->z) goto IncrementSFTask2;

StarFlagExit2:
    goto Return; // otherwise leave

//------------------------------------------------------------------------

MovePiranhaPlant:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // check enemy state
    if ((!e->z)) goto PutinPipe;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyFrameTimer + e->x))); // check enemy's timer here
    if ((!e->z)) goto PutinPipe;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PiranhaPlant_MoveFlag + e->x))); // check movement flag
    if ((!e->z)) goto SetupToMovePPlant;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PiranhaPlant_Y_Speed + e->x))); // if currently rising, branch
    if (e->n) goto ReversePlantSpeed;
    smb_push_ret(e, 373); goto PlayerEnemyDiff; Return_373: // get horizontal difference between player and
    if ((!e->n)) goto ChkPlayerNearPipe;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // otherwise get saved horizontal difference
    smb_xor(e, &e->a, (uint8_t)0xff);
    e->c = (uint8_t)0; // and change to two's compliment
    smb_add(e, &e->a, (uint8_t)0x01);
    smb_write(e, 0x00, e->a); // save as new horizontal difference

ChkPlayerNearPipe:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // get saved horizontal difference
    smb_compare(e, e->a, 0x21);
    if ((!e->c)) goto PutinPipe;

ReversePlantSpeed:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PiranhaPlant_Y_Speed + e->x))); // get vertical speed
    smb_xor(e, &e->a, (uint8_t)0xff);
    e->c = (uint8_t)0; // change to two's compliment
    smb_add(e, &e->a, (uint8_t)0x01);
    smb_write(e, (PiranhaPlant_Y_Speed + e->x), e->a); // save as new vertical speed
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(PiranhaPlant_MoveFlag + e->x), &tmp); smb_inc(e, p_tmp); } // increment to set movement flag

SetupToMovePPlant:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PiranhaPlantDownYPos + e->x))); // get original vertical coordinate (lowest point)
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(PiranhaPlant_Y_Speed + e->x))); // get vertical speed
    if ((!e->n)) goto RiseFallPiranhaPlant;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PiranhaPlantUpYPos + e->x))); // otherwise get other vertical coordinate (highest point)

RiseFallPiranhaPlant:
    smb_write(e, 0x00, e->a); // save vertical coordinate here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_shr(e, &e->a, 1);
    if ((!e->c)) goto PutinPipe;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // get master timer control
    if ((!e->z)) goto PutinPipe;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get current vertical coordinate
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PiranhaPlant_Y_Speed + e->x))); // add vertical speed to move up or down
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // save as new vertical coordinate
    smb_compare(e, e->a, smb_read(e, (uint16_t)0x00)); // compare against low or high coordinate
    if ((!e->z)) goto PutinPipe;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (PiranhaPlant_MoveFlag + e->x), e->a); // otherwise clear movement flag
    smb_set(e, &e->a, (uint8_t)0x40);
    smb_write(e, (EnemyFrameTimer + e->x), e->a); // set timer to delay piranha plant movement

PutinPipe:
    smb_set(e, &e->a, (uint8_t)0b00100000); // set background priority bit in sprite
    smb_write(e, (Enemy_SprAttrib + e->x), e->a); // attributes to give illusion of being inside pipe
    goto Return; // then leave

//------------------------------------------------------------------------

FirebarSpin:
    smb_write(e, 0x07, e->a); // save spinning speed here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarSpinDirection + e->x))); // check spinning direction
    if ((!e->z)) goto SpinCounterClockwise;
    smb_set(e, &e->y, (uint8_t)0x18); // possibly residual ldy
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarSpinState_Low + e->x)));
    e->c = (uint8_t)0; // add spinning speed to what would normally be
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x07)); // the horizontal speed
    smb_write(e, (FirebarSpinState_Low + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarSpinState_High + e->x))); // add carry to what would normally be the vertical speed
    smb_add(e, &e->a, (uint8_t)0x00);
    goto Return;

//------------------------------------------------------------------------

SpinCounterClockwise:
    smb_set(e, &e->y, (uint8_t)0x08); // possibly residual ldy
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarSpinState_Low + e->x)));
    e->c = (uint8_t)1; // subtract spinning speed to what would normally be
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x07)); // the horizontal speed
    smb_write(e, (FirebarSpinState_Low + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirebarSpinState_High + e->x))); // add carry to what would normally be the vertical speed
    smb_sub(e, &e->a, (uint8_t)0x00);
    goto Return;

//------------------------------------------------------------------------

BalancePlatform:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_HighPos + e->x))); // check high byte of vertical position
    smb_compare(e, e->a, 0x03);
    if ((!e->z)) goto DoBPl;
    goto EraseEnemyObject; // if far below screen, kill the object

DoBPl: // get object's state (set to $ff or other platform offset)
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    if ((!e->n)) goto CheckBalPlatform;
    goto Return;

//------------------------------------------------------------------------

CheckBalPlatform:
    smb_set(e, &e->y, (uint8_t)e->a); // save offset from state as Y
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlatformCollisionFlag + e->x))); // get collision flag of platform
    smb_write(e, 0x00, e->a); // store here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_MovingDir + e->x))); // get moving direction
    if (e->z) goto ChkForFall;
    goto PlatformFall; // if set, jump here

ChkForFall:
    smb_set(e, &e->a, (uint8_t)0x2d); // check if platform is above a certain point
    smb_compare(e, e->a, smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    if ((!e->c)) goto ChkOtherForFall;
    smb_compare(e, e->y, smb_read(e, (uint16_t)0x00)); // if collision flag is set to same value as
    if (e->z) goto MakePlatformFall;
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x02); // otherwise add 2 pixels to vertical position
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // of current platform and branch elsewhere
    goto StopPlatforms; // to make platforms stop

MakePlatformFall:
    goto InitPlatformFall; // make platforms fall

ChkOtherForFall:
    smb_compare(e, e->a, smb_read(e, (uint16_t)(Enemy_Y_Position + e->y))); // check if other platform is above a certain point
    if ((!e->c)) goto ChkToMoveBalPlat;
    smb_compare(e, e->x, smb_read(e, (uint16_t)0x00)); // if collision flag is set to same value as
    if (e->z) goto MakePlatformFall;
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x02); // otherwise add 2 pixels to vertical position
    smb_write(e, (Enemy_Y_Position + e->y), e->a); // of other platform and branch elsewhere
    goto StopPlatforms; // jump to stop movement and do not return

ChkToMoveBalPlat:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // save vertical position to stack
    smb_pha(e);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlatformCollisionFlag + e->x))); // get collision flag
    if ((!e->n)) goto ColFlg;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_MoveForce + e->x)));
    e->c = (uint8_t)0; // add $05 to contents of moveforce, whatever they be
    smb_add(e, &e->a, (uint8_t)0x05);
    smb_write(e, 0x00, e->a); // store here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Speed + e->x)));
    smb_add(e, &e->a, (uint8_t)0x00); // add carry to vertical speed
    if (e->n) goto PlatDn;
    if ((!e->z)) goto PlatUp;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_compare(e, e->a, 0x0b); // check if there's still a little force left
    if ((!e->c)) goto PlatSt;
    if (e->c) goto PlatUp;

ColFlg: // if collision flag matches
    smb_compare(e, e->a, smb_read(e, (uint16_t)ObjectOffset));
    if (e->z) goto PlatDn;

PlatUp: // do a sub to move upwards
    smb_push_ret(e, 374); goto MovePlatformUp; Return_374:
    goto DoOtherPlatform; // jump ahead to remaining code

PlatSt: // do a sub to stop movement
    smb_push_ret(e, 375); goto StopPlatforms; Return_375:
    goto DoOtherPlatform; // jump ahead to remaining code

PlatDn: // do a sub to move downwards
    smb_push_ret(e, 376); goto MovePlatformDown; Return_376:

DoOtherPlatform:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // get offset of other platform
    smb_pla(e); // get old vertical coordinate from stack
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get difference of old vs. new coordinate
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->y))); // add difference to vertical coordinate of other
    smb_write(e, (Enemy_Y_Position + e->y), e->a); // platform to move it in the opposite direction
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlatformCollisionFlag + e->x))); // if no collision, skip this part here
    if (e->n) goto DrawEraseRope;
    smb_set(e, &e->x, (uint8_t)e->a); // put offset which collision occurred here
    smb_push_ret(e, 377); goto PositionPlayerOnVPlat; Return_377: // and use it to position player accordingly

DrawEraseRope:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Speed + e->y))); // check to see if current platform is
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_MoveForce + e->y))); // moving at all
    if (e->z) goto ExitRp;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset)); // get vram buffer offset
    smb_compare(e, e->x, 0x20); // if offset beyond a certain point, go ahead
    if (e->c) goto ExitRp;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Speed + e->y)));
    smb_pha(e); // save two copies of vertical speed to stack
    smb_pha(e);
    smb_push_ret(e, 378); goto SetupPlatformRope; Return_378: // do a sub to figure out where to put new bg tiles
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // write name table address to vram buffer
    smb_write(e, (VRAM_Buffer1 + e->x), e->a); // first the high byte, then the low
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_write(e, ((VRAM_Buffer1 + 1) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x02); // set length for 2 bytes
    smb_write(e, ((VRAM_Buffer1 + 2) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Speed + e->y))); // if platform moving upwards, branch
    if (e->n) goto EraseR1;
    smb_set(e, &e->a, (uint8_t)0xa2);
    smb_write(e, ((VRAM_Buffer1 + 3) + e->x), e->a); // otherwise put tile numbers for left
    smb_set(e, &e->a, (uint8_t)0xa3); // and right sides of rope in vram buffer
    smb_write(e, ((VRAM_Buffer1 + 4) + e->x), e->a);
    goto OtherRope; // jump to skip this part

EraseR1: // put blank tiles in vram buffer
    smb_set(e, &e->a, (uint8_t)0x24);
    smb_write(e, ((VRAM_Buffer1 + 3) + e->x), e->a); // to erase rope
    smb_write(e, ((VRAM_Buffer1 + 4) + e->x), e->a);

OtherRope:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->y))); // get offset of other platform from state
    smb_set(e, &e->y, (uint8_t)e->a); // use as Y here
    smb_pla(e); // pull second copy of vertical speed from stack
    smb_xor(e, &e->a, (uint8_t)0xff); // invert bits to reverse speed
    smb_push_ret(e, 379); goto SetupPlatformRope; Return_379: // do sub again to figure out where to put bg tiles
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // write name table address to vram buffer
    smb_write(e, ((VRAM_Buffer1 + 5) + e->x), e->a); // this time we're doing putting tiles for
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // the other platform
    smb_write(e, ((VRAM_Buffer1 + 6) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, ((VRAM_Buffer1 + 7) + e->x), e->a); // set length again for 2 bytes
    smb_pla(e); // pull first copy of vertical speed from stack
    if ((!e->n)) goto EraseR2;
    smb_set(e, &e->a, (uint8_t)0xa2);
    smb_write(e, ((VRAM_Buffer1 + 8) + e->x), e->a); // otherwise put tile numbers for left
    smb_set(e, &e->a, (uint8_t)0xa3); // and right sides of rope in vram
    smb_write(e, ((VRAM_Buffer1 + 9) + e->x), e->a); // transfer buffer
    goto EndRp; // jump to skip this part

EraseR2: // put blank tiles in vram buffer
    smb_set(e, &e->a, (uint8_t)0x24);
    smb_write(e, ((VRAM_Buffer1 + 8) + e->x), e->a); // to erase rope
    smb_write(e, ((VRAM_Buffer1 + 9) + e->x), e->a);

EndRp: // put null terminator at the end
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, ((VRAM_Buffer1 + 10) + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset)); // add ten bytes to the vram buffer offset
    e->c = (uint8_t)0; // and store
    smb_add(e, &e->a, (uint8_t)10);
    smb_write(e, VRAM_Buffer1_Offset, e->a);

ExitRp: // get enemy object buffer offset and leave
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

SetupPlatformRope:
    smb_pha(e); // save second/third copy to stack
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->y))); // get horizontal coordinate
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // add eight pixels
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode)); // if secondary hard mode flag set,
    if ((!e->z)) goto GetLRp;
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x10); // otherwise add sixteen more pixels

GetLRp: // save modified horizontal coordinate to stack
    smb_pha(e);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->y)));
    smb_add(e, &e->a, (uint8_t)0x00); // add carry to page location
    smb_write(e, 0x02, e->a); // and save here
    smb_pla(e); // pull modified horizontal coordinate
    smb_and(e, &e->a, (uint8_t)0b11110000); // from the stack, mask out low nybble
    smb_shr(e, &e->a, 1); // and shift three bits to the right
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_write(e, 0x00, e->a); // store result here as part of name table low byte
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->y))); // get vertical coordinate
    smb_pla(e); // get second/third copy of vertical speed from stack
    if ((!e->n)) goto GetHRp;
    smb_set(e, &e->a, (uint8_t)e->x);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // add eight to vertical coordinate and
    smb_set(e, &e->x, (uint8_t)e->a); // save as X

GetHRp: // move vertical coordinate to A
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)VRAM_Buffer1_Offset)); // get vram buffer offset
    smb_shl(e, &e->a, 1);
    smb_rol(e, &e->a); // rotate d7 to d0 and d6 into carry
    smb_pha(e); // save modified vertical coordinate to stack
    smb_rol(e, &e->a); // rotate carry to d0, thus d7 and d6 are at 2 LSB
    smb_and(e, &e->a, (uint8_t)0b00000011); // mask out all bits but d7 and d6, then set
    smb_or(e, &e->a, (uint8_t)0b00100000); // d5 to get appropriate high byte of name table
    smb_write(e, 0x01, e->a); // address, then store
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // get saved page location from earlier
    smb_and(e, &e->a, (uint8_t)0x01); // mask out all but LSB
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1); // shift twice to the left and save with the
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // rest of the bits of the high byte, to get
    smb_write(e, 0x01, e->a); // the proper name table and the right place on it
    smb_pla(e); // get modified vertical coordinate from stack
    smb_and(e, &e->a, (uint8_t)0b11100000); // mask out low nybble and LSB of high nybble
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // add to horizontal part saved here
    smb_write(e, 0x00, e->a); // save as name table low byte
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->y)));
    smb_compare(e, e->a, 0xe8); // if vertical position not below the
    if ((!e->c)) goto ExPRp;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_and(e, &e->a, (uint8_t)0b10111111); // mask out d6 of low byte of name table address
    smb_write(e, 0x00, e->a);

ExPRp: // leave!
    goto Return;

//------------------------------------------------------------------------

InitPlatformFall:
    smb_set(e, &e->a, (uint8_t)e->y); // move offset of other platform from Y to X
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_push_ret(e, 380); goto GetEnemyOffscreenBits; Return_380: // get offscreen bits
    smb_set(e, &e->a, (uint8_t)0x06);
    smb_push_ret(e, 381); goto SetupFloateyNumber; Return_381: // award 1000 points to player
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Rel_XPos));
    smb_write(e, (FloateyNum_X_Pos + e->x), e->a); // put floatey number coordinates where player is
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    smb_write(e, (FloateyNum_Y_Pos + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x01); // set moving direction as flag for
    smb_write(e, (Enemy_MovingDir + e->x), e->a); // falling platforms

StopPlatforms:
    smb_push_ret(e, 382); goto InitVStf; Return_382: // initialize vertical speed and low byte
    smb_write(e, (Enemy_Y_Speed + e->y), e->a); // for both platforms and leave
    smb_write(e, (Enemy_Y_MoveForce + e->y), e->a);
    goto Return;

//------------------------------------------------------------------------

PlatformFall:
    smb_set(e, &e->a, (uint8_t)e->y); // save offset for other platform to stack
    smb_pha(e);
    smb_push_ret(e, 383); goto MoveFallingPlatform; Return_383: // make current platform fall
    smb_pla(e);
    smb_set(e, &e->x, (uint8_t)e->a); // pull offset from stack and save to X
    smb_push_ret(e, 384); goto MoveFallingPlatform; Return_384: // make other platform fall
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlatformCollisionFlag + e->x))); // if player not standing on either platform,
    if (e->n) goto ExPF;
    smb_set(e, &e->x, (uint8_t)e->a); // transfer collision flag offset as offset to X
    smb_push_ret(e, 385); goto PositionPlayerOnVPlat; Return_385: // and position player appropriately

ExPF: // get enemy object buffer offset and leave
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

YMovingPlatform:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Speed + e->x))); // if platform moving up or down, skip ahead to
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_MoveForce + e->x))); // check on other position
    if ((!e->z)) goto ChkYCenterPos;
    smb_write(e, (Enemy_YMF_Dummy + e->x), e->a); // initialize dummy variable
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    smb_compare(e, e->a, smb_read(e, (uint16_t)(YPlatformTopYPos + e->x))); // if current vertical position => top position, branch
    if (e->c) goto ChkYCenterPos;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b00000111); // check for every eighth frame
    if ((!e->z)) goto SkipIY;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_Y_Position + e->x), &tmp); smb_inc(e, p_tmp); } // increase vertical position every eighth frame

SkipIY: // skip ahead to last part
    goto ChkYPCollision;

ChkYCenterPos:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // if current vertical position < central position, branch
    smb_compare(e, e->a, smb_read(e, (uint16_t)(YPlatformCenterYPos + e->x))); // to slow ascent/move downwards
    if ((!e->c)) goto YMDown;
    smb_push_ret(e, 386); goto MovePlatformUp; Return_386: // otherwise start slowing descent/moving upwards
    goto ChkYPCollision;

YMDown: // start slowing ascent/moving downwards
    smb_push_ret(e, 387); goto MovePlatformDown; Return_387:

ChkYPCollision:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlatformCollisionFlag + e->x))); // if collision flag not set here, branch
    if (e->n) goto ExYPl;
    smb_push_ret(e, 388); goto PositionPlayerOnVPlat; Return_388: // otherwise position player appropriately

ExYPl: // leave
    goto Return;

//------------------------------------------------------------------------

XMovingPlatform:
    smb_set(e, &e->a, (uint8_t)0x0e); // load preset maximum value for secondary counter
    smb_push_ret(e, 389); goto XMoveCntr_Platform; Return_389: // do a sub to increment counters for movement
    smb_push_ret(e, 390); goto MoveWithXMCntrs; Return_390: // do a sub to move platform accordingly, and return value
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlatformCollisionFlag + e->x))); // if no collision with player,
    if (e->n) goto ExXMP;

PositionPlayerOnHPlat:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position));
    e->c = (uint8_t)0; // add saved value from second subroutine to
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // current player's position to position
    smb_write(e, Player_X_Position, e->a); // player accordingly in horizontal position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc)); // get player's page location
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x00)); // check to see if saved value here is positive or negative
    if (e->n) goto PPHSubt;
    smb_add(e, &e->a, (uint8_t)0x00); // otherwise add carry to page location
    goto SetPVar; // jump to skip subtraction

PPHSubt: // subtract borrow from page location
    smb_sub(e, &e->a, (uint8_t)0x00);

SetPVar: // save result to player's page location
    smb_write(e, Player_PageLoc, e->a);
    smb_write(e, Platform_X_Scroll, e->y); // put saved value from second sub here to be used later
    smb_push_ret(e, 391); goto PositionPlayerOnVPlat; Return_391: // position player vertically and appropriately

ExXMP: // and we are done here
    goto Return;

//------------------------------------------------------------------------

DropPlatform:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlatformCollisionFlag + e->x))); // if no collision between platform and player
    if (e->n) goto ExDPl;
    smb_push_ret(e, 392); goto MoveDropPlatform; Return_392: // otherwise do a sub to move platform down very quickly
    smb_push_ret(e, 393); goto PositionPlayerOnVPlat; Return_393: // do a sub to position player appropriately

ExDPl: // leave
    goto Return;

//------------------------------------------------------------------------

RightPlatform:
    smb_push_ret(e, 394); goto MoveEnemyHorizontally; Return_394: // move platform with current horizontal speed, if any
    smb_write(e, 0x00, e->a); // store saved value here (residual code)
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlatformCollisionFlag + e->x))); // check collision flag, if no collision between player
    if (e->n) goto ExRPl;
    smb_set(e, &e->a, (uint8_t)0x10);
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // otherwise set new speed (gets moving if motionless)
    smb_push_ret(e, 395); goto PositionPlayerOnHPlat; Return_395: // use saved value from earlier sub to position player

ExRPl: // then leave
    goto Return;

//------------------------------------------------------------------------

MoveLargeLiftPlat:
    smb_push_ret(e, 396); goto MoveLiftPlatforms; Return_396: // execute common to all large and small lift platforms
    goto ChkYPCollision; // branch to position player correctly

MoveSmallPlatform:
    smb_push_ret(e, 397); goto MoveLiftPlatforms; Return_397: // execute common to all large and small lift platforms
    goto ChkSmallPlatCollision; // branch to position player correctly

MoveLiftPlatforms:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if master timer control set, skip all of this
    if ((!e->z)) goto ExLiftP;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_YMF_Dummy + e->x)));
    e->c = (uint8_t)0; // add contents of movement amount to whatever's here
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_MoveForce + e->x)));
    smb_write(e, (Enemy_YMF_Dummy + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // add whatever vertical speed is set to current
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Speed + e->x))); // vertical position plus carry to move up or down
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // and then leave
    goto Return;

//------------------------------------------------------------------------

ChkSmallPlatCollision:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlatformCollisionFlag + e->x))); // get bounding box counter saved in collision flag
    if (e->z) goto ExLiftP;
    smb_push_ret(e, 398); goto PositionPlayerOnS_Plat; Return_398: // use to position player correctly

ExLiftP: // then leave
    goto Return;

//------------------------------------------------------------------------

OffscreenBoundsCheck:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check for cheep-cheep object
    smb_compare(e, e->a, FlyingCheepCheep); // branch to leave if found
    if (e->z) goto ExScrnBd;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_X_Pos)); // get horizontal coordinate for left side of screen
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->y, HammerBro); // check for hammer bro object
    if (e->z) goto LimitB;
    smb_compare(e, e->y, PiranhaPlant); // check for piranha plant object
    if ((!e->z)) goto ExtendLB;

LimitB: // add 56 pixels to coordinate if hammer bro or piranha plant
    smb_add(e, &e->a, (uint8_t)0x38);

ExtendLB: // subtract 72 pixels regardless of enemy object
    smb_sub(e, &e->a, (uint8_t)0x48);
    smb_write(e, 0x01, e->a); // store result here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_PageLoc));
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow from page location of left side
    smb_write(e, 0x00, e->a); // store result here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenRight_X_Pos)); // add 72 pixels to the right side horizontal coordinate
    smb_add(e, &e->a, (uint8_t)0x48);
    smb_write(e, 0x03, e->a); // store result here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenRight_PageLoc));
    smb_add(e, &e->a, (uint8_t)0x00); // then add the carry to the page location
    smb_write(e, 0x02, e->a); // and store result here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x))); // compare horizontal coordinate of the enemy object
    smb_compare(e, e->a, smb_read(e, (uint16_t)0x01)); // to modified horizontal left edge coordinate to get carry
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->x)));
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // then subtract it from the page coordinate of the enemy object
    if (e->n) goto TooFar;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x))); // compare horizontal coordinate of the enemy object
    smb_compare(e, e->a, smb_read(e, (uint16_t)0x03)); // to modified horizontal right edge coordinate to get carry
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->x)));
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // then subtract it from the page coordinate of the enemy object
    if (e->n) goto ExScrnBd;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // if at this point, enemy is offscreen to the right, so check
    smb_compare(e, e->a, HammerBro); // if in state used by spiny's egg, do not erase
    if (e->z) goto ExScrnBd;
    smb_compare(e, e->y, PiranhaPlant); // if piranha plant, do not erase
    if (e->z) goto ExScrnBd;
    smb_compare(e, e->y, FlagpoleFlagObject); // if flagpole flag, do not erase
    if (e->z) goto ExScrnBd;
    smb_compare(e, e->y, StarFlagObject); // if star flag, do not erase
    if (e->z) goto ExScrnBd;
    smb_compare(e, e->y, JumpspringObject); // if jumpspring, do not erase
    if (e->z) goto ExScrnBd;

TooFar: // erase object if necessary
    smb_push_ret(e, 399); goto EraseEnemyObject; Return_399:

ExScrnBd: // leave
    goto Return;

//------------------------------------------------------------------------

FireballEnemyCollision:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Fireball_State + e->x))); // check to see if fireball state is set at all
    if (e->z) goto ExitFBallEnemy;
    smb_shl(e, &e->a, 1);
    if (e->c) goto ExitFBallEnemy;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_shr(e, &e->a, 1); // get LSB of frame counter
    if (e->c) goto ExitFBallEnemy;
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_shl(e, &e->a, 1); // multiply fireball offset by four
    smb_shl(e, &e->a, 1);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x1c); // then add $1c or 28 bytes to it
    smb_set(e, &e->y, (uint8_t)e->a); // to use fireball's bounding box coordinates
    smb_set(e, &e->x, (uint8_t)0x04);

FireballEnemyCDLoop:
    smb_write(e, 0x01, e->x); // store enemy object offset here
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_pha(e); // push fireball offset to the stack
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00100000); // check to see if d5 is set in enemy state
    if ((!e->z)) goto NoFToECol;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->x))); // check to see if buffer flag is set
    if (e->z) goto NoFToECol;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check enemy identifier
    smb_compare(e, e->a, 0x24);
    if ((!e->c)) goto GoombaDie;
    smb_compare(e, e->a, 0x2b);
    if ((!e->c)) goto NoFToECol;

GoombaDie: // check for goomba identifier
    smb_compare(e, e->a, Goomba);
    if ((!e->z)) goto NotGoomba;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // otherwise check for defeated state
    smb_compare(e, e->a, 0x02); // if stomped or otherwise defeated,
    if (e->c) goto NoFToECol;

NotGoomba: // if any masked offscreen bits set,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyOffscrBitsMasked + e->x)));
    if ((!e->z)) goto NoFToECol;
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_shl(e, &e->a, 1); // otherwise multiply enemy offset by four
    smb_shl(e, &e->a, 1);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x04); // add 4 bytes to it
    smb_set(e, &e->x, (uint8_t)e->a); // to use enemy's bounding box coordinates
    smb_push_ret(e, 400); goto SprObjectCollisionCore; Return_400: // do fireball-to-enemy collision detection
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // return fireball's original offset
    if ((!e->c)) goto NoFToECol;
    smb_set(e, &e->a, (uint8_t)0b10000000);
    smb_write(e, (Fireball_State + e->x), e->a); // set d7 in enemy state
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x01)); // get enemy offset
    smb_push_ret(e, 401); goto HandleEnemyFBallCol; Return_401: // jump to handle fireball to enemy collision

NoFToECol: // pull fireball offset from stack
    smb_pla(e);
    smb_set(e, &e->y, (uint8_t)e->a); // put it in Y
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x01)); // get enemy object offset
    smb_dec(e, &e->x); // decrement it
    if ((!e->n)) goto FireballEnemyCDLoop;

ExitFBallEnemy:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get original fireball offset and leave
    goto Return;

//------------------------------------------------------------------------

HandleEnemyFBallCol:
    smb_push_ret(e, 402); goto RelativeEnemyPosition; Return_402: // get relative coordinate of enemy
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x01)); // get current enemy object offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->x))); // check buffer flag for d7 set
    if ((!e->n)) goto ChkBuzzyBeetle;
    smb_and(e, &e->a, (uint8_t)0b00001111); // otherwise mask out high nybble and
    smb_set(e, &e->x, (uint8_t)e->a); // use low nybble as enemy offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, Bowser); // check enemy identifier for bowser
    if (e->z) goto HurtBowser;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x01)); // otherwise retrieve current enemy offset

ChkBuzzyBeetle:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, BuzzyBeetle); // check for buzzy beetle
    if (e->z) goto ExHCF;
    smb_compare(e, e->a, Bowser); // check for bowser one more time (necessary if d7 of flag was clear)
    if ((!e->z)) goto ChkOtherEnemies;

HurtBowser:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)BowserHitPoints, &tmp); smb_dec(e, p_tmp); } // decrement bowser's hit points
    if ((!e->z)) goto ExHCF;
    smb_push_ret(e, 403); goto InitVStf; Return_403: // otherwise do sub to init vertical speed and movement force
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // initialize horizontal speed
    smb_write(e, EnemyFrenzyBuffer, e->a); // init enemy frenzy buffer
    smb_set(e, &e->a, (uint8_t)0xfe);
    smb_write(e, (Enemy_Y_Speed + e->x), e->a); // set vertical speed to make defeated bowser jump a little
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // use world number as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BowserIdentities + e->y))); // get enemy identifier to replace bowser with
    smb_write(e, (Enemy_ID + e->x), e->a); // set as new enemy identifier
    smb_set(e, &e->a, (uint8_t)0x20); // set A to use starting value for state
    smb_compare(e, e->y, 0x03); // check to see if using offset of 3 or more
    if (e->c) goto SetDBSte;
    smb_or(e, &e->a, (uint8_t)0x03); // otherwise add 3 to enemy state

SetDBSte: // set defeated enemy state
    smb_write(e, (Enemy_State + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)Sfx_BowserFall);
    smb_write(e, Square2SoundQueue, e->a); // load bowser defeat sound
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x01)); // get enemy offset
    smb_set(e, &e->a, (uint8_t)0x09); // award 5000 points to player for defeating bowser
    if ((!e->z)) goto EnemySmackScore;

ChkOtherEnemies:
    smb_compare(e, e->a, BulletBill_FrenzyVar);
    if (e->z) goto ExHCF;
    smb_compare(e, e->a, Podoboo);
    if (e->z) goto ExHCF;
    smb_compare(e, e->a, 0x15);
    if (e->c) goto ExHCF;

ShellOrBlockDefeat:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check for piranha plant
    smb_compare(e, e->a, PiranhaPlant);
    if ((!e->z)) goto StnE;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    smb_add(e, &e->a, (uint8_t)0x18); // add 24 pixels to enemy object's vertical position
    smb_write(e, (Enemy_Y_Position + e->x), e->a);

StnE: // do yet another sub
    smb_push_ret(e, 404); goto ChkToStunEnemies; Return_404:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00011111); // mask out 2 MSB of enemy object's state
    smb_or(e, &e->a, (uint8_t)0b00100000); // set d5 to defeat enemy and save as new state
    smb_write(e, (Enemy_State + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x02); // award 200 points by default
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check for hammer bro
    smb_compare(e, e->y, HammerBro);
    if ((!e->z)) goto GoombaPoints;
    smb_set(e, &e->a, (uint8_t)0x06); // award 1000 points for hammer bro

GoombaPoints:
    smb_compare(e, e->y, Goomba); // check for goomba
    if ((!e->z)) goto EnemySmackScore;
    smb_set(e, &e->a, (uint8_t)0x01); // award 100 points for goomba

EnemySmackScore:
    smb_push_ret(e, 405); goto SetupFloateyNumber; Return_405: // update necessary score variables
    smb_set(e, &e->a, (uint8_t)Sfx_EnemySmack); // play smack enemy sound
    smb_write(e, Square1SoundQueue, e->a);

ExHCF: // and now let's leave
    goto Return;

//------------------------------------------------------------------------

PlayerHammerCollision:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_shr(e, &e->a, 1); // shift d0 into carry
    if ((!e->c)) goto ExPHC;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if either master timer control
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Misc_OffscreenBits)); // or any offscreen bits for hammer are set,
    if ((!e->z)) goto ExPHC;
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_shl(e, &e->a, 1); // multiply misc object offset by four
    smb_shl(e, &e->a, 1);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x24); // add 36 or $24 bytes to get proper offset
    smb_set(e, &e->y, (uint8_t)e->a); // for misc object bounding box coordinates
    smb_push_ret(e, 406); goto PlayerCollisionCore; Return_406: // do player-to-hammer collision detection
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get misc object offset
    if ((!e->c)) goto ClHCol;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_Collision_Flag + e->x))); // otherwise read collision flag
    if ((!e->z)) goto ExPHC;
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Misc_Collision_Flag + e->x), e->a); // otherwise set collision flag now
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_X_Speed + e->x)));
    smb_xor(e, &e->a, (uint8_t)0xff); // get two's compliment of
    e->c = (uint8_t)0; // hammer's horizontal speed
    smb_add(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Misc_X_Speed + e->x), e->a); // set to send hammer flying the opposite direction
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)StarInvincibleTimer)); // if star mario invincibility timer set,
    if ((!e->z)) goto ExPHC;
    goto InjurePlayer; // otherwise jump to hurt player, do not return

ClHCol: // clear collision flag
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (Misc_Collision_Flag + e->x), e->a);

ExPHC:
    goto Return;

//------------------------------------------------------------------------

HandlePowerUpCollision:
    smb_push_ret(e, 407); goto EraseEnemyObject; Return_407: // erase the power-up object
    smb_set(e, &e->a, (uint8_t)0x06);
    smb_push_ret(e, 408); goto SetupFloateyNumber; Return_408: // award 1000 points to player by default
    smb_set(e, &e->a, (uint8_t)Sfx_PowerUpGrab);
    smb_write(e, Square2SoundQueue, e->a); // play the power-up sound
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PowerUpType)); // check power-up type
    smb_compare(e, e->a, 0x02);
    if ((!e->c)) goto Shroom_Flower_PUp;
    smb_compare(e, e->a, 0x03);
    if (e->z) goto SetFor1Up;
    smb_set(e, &e->a, (uint8_t)0x23); // otherwise set star mario invincibility
    smb_write(e, StarInvincibleTimer, e->a); // timer, and load the star mario music
    smb_set(e, &e->a, (uint8_t)StarPowerMusic); // into the area music queue, then leave
    smb_write(e, AreaMusicQueue, e->a);
    goto Return;

//------------------------------------------------------------------------

Shroom_Flower_PUp:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerStatus)); // if player status = small, branch
    if (e->z) goto UpToSuper;
    smb_compare(e, e->a, 0x01); // if player status not super, leave
    if ((!e->z)) goto NoPUp;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy offset, not necessary
    smb_set(e, &e->a, (uint8_t)0x02); // set player status to fiery
    smb_write(e, PlayerStatus, e->a);
    smb_push_ret(e, 409); goto GetPlayerColors; Return_409: // run sub to change colors of player
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy offset again, and again not necessary
    smb_set(e, &e->a, (uint8_t)0x0c); // set value to be used by subroutine tree (fiery)
    goto UpToFiery; // jump to set values accordingly

SetFor1Up:
    smb_set(e, &e->a, (uint8_t)0x0b); // change 1000 points into 1-up instead
    smb_write(e, (FloateyNum_Control + e->x), e->a); // and then leave
    goto Return;

//------------------------------------------------------------------------

UpToSuper:
    smb_set(e, &e->a, (uint8_t)0x01); // set player status to super
    smb_write(e, PlayerStatus, e->a);
    smb_set(e, &e->a, (uint8_t)0x09); // set value to be used by subroutine tree (super)

UpToFiery:
    smb_set(e, &e->y, (uint8_t)0x00); // set value to be used as new player state
    smb_push_ret(e, 410); goto SetPRout; Return_410: // set values to stop certain things in motion

NoPUp:
    goto Return;

//------------------------------------------------------------------------

PlayerEnemyCollision:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // check counter for d0 set
    smb_shr(e, &e->a, 1);
    if (e->c) goto NoPUp;
    smb_push_ret(e, 411); goto CheckPlayerVertical; Return_411: // if player object is completely offscreen or
    if (e->c) goto NoPECol;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyOffscrBitsMasked + e->x))); // if current enemy is offscreen by any amount,
    if ((!e->z)) goto NoPECol;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->a, 0x08); // if not set to run player control routine
    if ((!e->z)) goto NoPECol;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00100000); // if enemy state has d5 set, branch to leave
    if ((!e->z)) goto NoPECol;
    smb_push_ret(e, 412); goto GetEnemyBoundBoxOfs; Return_412: // get bounding box offset for current enemy object
    smb_push_ret(e, 413); goto PlayerCollisionCore; Return_413: // do collision detection on player vs. enemy
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object buffer offset
    if (e->c) goto CheckForPUpCollision;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_CollisionBits + e->x)));
    smb_and(e, &e->a, (uint8_t)0b11111110); // otherwise, clear d0 of current enemy object's
    smb_write(e, (Enemy_CollisionBits + e->x), e->a); // collision bit

NoPECol:
    goto Return;

//------------------------------------------------------------------------

CheckForPUpCollision:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->y, PowerUpObject); // check for power-up object
    if ((!e->z)) goto EColl;
    goto HandlePowerUpCollision; // otherwise, unconditional jump backwards

EColl: // if star mario invincibility timer expired,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)StarInvincibleTimer));
    if (e->z) goto HandlePECollisions;
    goto ShellOrBlockDefeat; // hit with a shell, or from beneath

HandlePECollisions:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_CollisionBits + e->x))); // check enemy collision bits for d0 set
    smb_and(e, &e->a, (uint8_t)0b00000001); // or for being offscreen at all
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyOffscrBitsMasked + e->x)));
    if ((!e->z)) goto ExPEC;
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_CollisionBits + e->x))); // otherwise set d0 now
    smb_write(e, (Enemy_CollisionBits + e->x), e->a);
    smb_compare(e, e->y, Spiny); // branch if spiny
    if (e->z) goto ChkForPlayerInjury;
    smb_compare(e, e->y, PiranhaPlant); // branch if piranha plant
    if (e->z) goto InjurePlayer;
    smb_compare(e, e->y, Podoboo); // branch if podoboo
    if (e->z) goto InjurePlayer;
    smb_compare(e, e->y, BulletBill_CannonVar); // branch if bullet bill
    if (e->z) goto ChkForPlayerInjury;
    smb_compare(e, e->y, 0x15); // branch if object => $15
    if (e->c) goto InjurePlayer;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType)); // branch if water type level
    if (e->z) goto InjurePlayer;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // branch if d7 of enemy state was set
    smb_shl(e, &e->a, 1);
    if (e->c) goto ChkForPlayerInjury;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // mask out all but 3 LSB of enemy state
    smb_and(e, &e->a, (uint8_t)0b00000111);
    smb_compare(e, e->a, 0x02); // branch if enemy is in normal or falling state
    if ((!e->c)) goto ChkForPlayerInjury;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // branch to leave if goomba in defeated state
    smb_compare(e, e->a, Goomba);
    if (e->z) goto ExPEC;
    smb_set(e, &e->a, (uint8_t)Sfx_EnemySmack); // play smack enemy sound
    smb_write(e, Square1SoundQueue, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // set d7 in enemy state, thus become moving shell
    smb_or(e, &e->a, (uint8_t)0b10000000);
    smb_write(e, (Enemy_State + e->x), e->a);
    smb_push_ret(e, 414); goto EnemyFacePlayer; Return_414: // set moving direction and get offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(KickedShellXSpdData + e->y))); // load and set horizontal speed data with offset
    smb_write(e, (Enemy_X_Speed + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x03); // add three to whatever the stomp counter contains
    e->c = (uint8_t)0; // to give points for kicking the shell
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)StompChainCounter));
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(EnemyIntervalTimer + e->x))); // check shell enemy's timer
    smb_compare(e, e->y, 0x03); // if above a certain point, branch using the points
    if (e->c) goto KSPts;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(KickedShellPtsData + e->y))); // otherwise, set points based on proximity to timer expiration

KSPts: // set values for floatey number now
    smb_push_ret(e, 415); goto SetupFloateyNumber; Return_415:

ExPEC: // leave!!!
    goto Return;

//------------------------------------------------------------------------

ChkForPlayerInjury:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Speed)); // check player's vertical speed
    if (e->n) goto ChkInj;
    if ((!e->z)) goto EnemyStomped;

ChkInj: // branch if enemy object < $07
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, Bloober);
    if ((!e->c)) goto ChkETmrs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // add 12 pixels to player's vertical position
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x0c);
    smb_compare(e, e->a, smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // compare modified player's position to enemy's position
    if ((!e->c)) goto EnemyStomped;

ChkETmrs: // check stomp timer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)StompTimer));
    if ((!e->z)) goto EnemyStomped;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)InjuryTimer)); // check to see if injured invincibility timer still
    if ((!e->z)) goto ExInjColRoutines;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Rel_XPos));
    smb_compare(e, e->a, smb_read(e, (uint16_t)Enemy_Rel_XPos)); // if player's relative position to the left of enemy's
    if ((!e->c)) goto TInjE;
    goto ChkEnemyFaceRight; // otherwise do a jump here

TInjE: // if enemy moving towards the left,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_MovingDir + e->x)));
    smb_compare(e, e->a, 0x01); // branch, otherwise do a jump here
    if ((!e->z)) goto InjurePlayer;
    goto LInj;

InjurePlayer:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)InjuryTimer)); // check again to see if injured invincibility timer is
    if ((!e->z)) goto ExInjColRoutines;

ForceInjury:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)PlayerStatus)); // check player's status
    if (e->z) goto KillPlayer;
    smb_write(e, PlayerStatus, e->a); // otherwise set player's status to small
    smb_set(e, &e->a, (uint8_t)0x08);
    smb_write(e, InjuryTimer, e->a); // set injured invincibility timer
    smb_shl(e, &e->a, 1);
    smb_write(e, Square1SoundQueue, e->a); // play pipedown/injury sound
    smb_push_ret(e, 416); goto GetPlayerColors; Return_416: // change player's palette if necessary
    smb_set(e, &e->a, (uint8_t)0x0a); // set subroutine to run on next frame

SetKRout: // set new player state
    smb_set(e, &e->y, (uint8_t)0x01);

SetPRout: // load new value to run subroutine on next frame
    smb_write(e, GameEngineSubroutine, e->a);
    smb_write(e, Player_State, e->y); // store new player state
    smb_set(e, &e->y, (uint8_t)0xff);
    smb_write(e, TimerControl, e->y); // set master timer control flag to halt timers
    smb_inc(e, &e->y);
    smb_write(e, ScrollAmount, e->y); // initialize scroll speed

ExInjColRoutines:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy offset and leave
    goto Return;

//------------------------------------------------------------------------

KillPlayer:
    smb_write(e, Player_X_Speed, e->x); // halt player's horizontal movement by initializing speed
    smb_inc(e, &e->x);
    smb_write(e, EventMusicQueue, e->x); // set event music queue to death music
    smb_set(e, &e->a, (uint8_t)0xfc);
    smb_write(e, Player_Y_Speed, e->a); // set new vertical speed
    smb_set(e, &e->a, (uint8_t)0x0b); // set subroutine to run on next frame
    if ((!e->z)) goto SetKRout;

EnemyStomped:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check for spiny, branch to hurt player
    smb_compare(e, e->a, Spiny); // if found
    if (e->z) goto InjurePlayer;
    smb_set(e, &e->a, (uint8_t)Sfx_EnemyStomp); // otherwise play stomp/swim sound
    smb_write(e, Square1SoundQueue, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_set(e, &e->y, (uint8_t)0x00); // initialize points data offset for stomped enemies
    smb_compare(e, e->a, FlyingCheepCheep); // branch for cheep-cheep
    if (e->z) goto EnemyStompedPts;
    smb_compare(e, e->a, BulletBill_FrenzyVar); // branch for either bullet bill object
    if (e->z) goto EnemyStompedPts;
    smb_compare(e, e->a, BulletBill_CannonVar);
    if (e->z) goto EnemyStompedPts;
    smb_compare(e, e->a, Podoboo); // branch for podoboo (this branch is logically impossible
    if (e->z) goto EnemyStompedPts;
    smb_inc(e, &e->y); // increment points data offset
    smb_compare(e, e->a, HammerBro); // branch for hammer bro
    if (e->z) goto EnemyStompedPts;
    smb_inc(e, &e->y); // increment points data offset
    smb_compare(e, e->a, Lakitu); // branch for lakitu
    if (e->z) goto EnemyStompedPts;
    smb_inc(e, &e->y); // increment points data offset
    smb_compare(e, e->a, Bloober); // branch if NOT bloober
    if ((!e->z)) goto ChkForDemoteKoopa;

EnemyStompedPts:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(StompedEnemyPtsData + e->y))); // load points data using offset in Y
    smb_push_ret(e, 417); goto SetupFloateyNumber; Return_417: // run sub to set floatey number controls
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_MovingDir + e->x)));
    smb_pha(e); // save enemy movement direction to stack
    smb_push_ret(e, 418); goto SetStun; Return_418: // run sub to kill enemy
    smb_pla(e);
    smb_write(e, (Enemy_MovingDir + e->x), e->a); // return enemy movement direction from stack
    smb_set(e, &e->a, (uint8_t)0b00100000);
    smb_write(e, (Enemy_State + e->x), e->a); // set d5 in enemy state
    smb_push_ret(e, 419); goto InitVStf; Return_419: // nullify vertical speed, physics-related thing,
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // and horizontal speed
    smb_set(e, &e->a, (uint8_t)0xfd); // set player's vertical speed, to give bounce
    smb_write(e, Player_Y_Speed, e->a);
    goto Return;

//------------------------------------------------------------------------

ChkForDemoteKoopa:
    smb_compare(e, e->a, 0x09); // branch elsewhere if enemy object < $09
    if ((!e->c)) goto HandleStompedShellE;
    smb_and(e, &e->a, (uint8_t)0b00000001); // demote koopa paratroopas to ordinary troopas
    smb_write(e, (Enemy_ID + e->x), e->a);
    smb_set(e, &e->y, (uint8_t)0x00); // return enemy to normal state
    smb_write(e, (Enemy_State + e->x), e->y);
    smb_set(e, &e->a, (uint8_t)0x03); // award 400 points to the player
    smb_push_ret(e, 420); goto SetupFloateyNumber; Return_420:
    smb_push_ret(e, 421); goto InitVStf; Return_421: // nullify physics-related thing and vertical speed
    smb_push_ret(e, 422); goto EnemyFacePlayer; Return_422: // turn enemy around if necessary
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(DemotedKoopaXSpdData + e->y)));
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // set appropriate moving speed based on direction
    goto SBnce; // then move onto something else

HandleStompedShellE:
    smb_set(e, &e->a, (uint8_t)0x04); // set defeated state for enemy
    smb_write(e, (Enemy_State + e->x), e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)StompChainCounter, &tmp); smb_inc(e, p_tmp); } // increment the stomp counter
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)StompChainCounter)); // add whatever is in the stomp counter
    e->c = (uint8_t)0; // to whatever is in the stomp timer
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)StompTimer));
    smb_push_ret(e, 423); goto SetupFloateyNumber; Return_423: // award points accordingly
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)StompTimer, &tmp); smb_inc(e, p_tmp); } // increment stomp timer of some sort
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)PrimaryHardMode)); // check primary hard mode flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(RevivalRateData + e->y))); // load timer setting according to flag
    smb_write(e, (EnemyIntervalTimer + e->x), e->a); // set as enemy timer to revive stomped enemy

SBnce: // set player's vertical speed for bounce
    smb_set(e, &e->a, (uint8_t)0xfc);
    smb_write(e, Player_Y_Speed, e->a); // and then leave!!!
    goto Return;

//------------------------------------------------------------------------

ChkEnemyFaceRight:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_MovingDir + e->x))); // check to see if enemy is moving to the right
    smb_compare(e, e->a, 0x01);
    if ((!e->z)) goto LInj;
    goto InjurePlayer; // otherwise go back to hurt player

LInj: // turn the enemy around, if necessary
    smb_push_ret(e, 424); goto EnemyTurnAround; Return_424:
    goto InjurePlayer; // go back to hurt player

EnemyFacePlayer:
    smb_set(e, &e->y, (uint8_t)0x01); // set to move right by default
    smb_push_ret(e, 425); goto PlayerEnemyDiff; Return_425: // get horizontal difference between player and enemy
    if ((!e->n)) goto SFcRt;
    smb_inc(e, &e->y); // otherwise, increment to set to move to the left

SFcRt: // set moving direction here
    smb_write(e, (Enemy_MovingDir + e->x), e->y);
    smb_dec(e, &e->y); // then decrement to use as a proper offset
    goto Return;

//------------------------------------------------------------------------

SetupFloateyNumber:
    smb_write(e, (FloateyNum_Control + e->x), e->a); // set number of points control for floatey numbers
    smb_set(e, &e->a, (uint8_t)0x30);
    smb_write(e, (FloateyNum_Timer + e->x), e->a); // set timer for floatey numbers
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    smb_write(e, (FloateyNum_Y_Pos + e->x), e->a); // set vertical coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos));
    smb_write(e, (FloateyNum_X_Pos + e->x), e->a); // set horizontal coordinate and leave

ExSFN:
    goto Return;

//------------------------------------------------------------------------

EnemiesCollision:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // check counter for d0 set
    smb_shr(e, &e->a, 1);
    if ((!e->c)) goto ExSFN;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType));
    if (e->z) goto ExSFN;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, 0x15); // if enemy object => $15, branch to leave
    if (e->c) goto ExitECRoutine;
    smb_compare(e, e->a, Lakitu); // if lakitu, branch to leave
    if (e->z) goto ExitECRoutine;
    smb_compare(e, e->a, PiranhaPlant); // if piranha plant, branch to leave
    if (e->z) goto ExitECRoutine;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyOffscrBitsMasked + e->x))); // if masked offscreen bits nonzero, branch to leave
    if ((!e->z)) goto ExitECRoutine;
    smb_push_ret(e, 426); goto GetEnemyBoundBoxOfs; Return_426: // otherwise, do sub, get appropriate bounding box offset for
    smb_dec(e, &e->x); // first enemy we're going to compare, then decrement for second
    if (e->n) goto ExitECRoutine;

ECLoop: // save enemy object buffer offset for second enemy here
    smb_write(e, 0x01, e->x);
    smb_set(e, &e->a, (uint8_t)e->y); // save first enemy's bounding box offset to stack
    smb_pha(e);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Flag + e->x))); // check enemy object enable flag
    if (e->z) goto ReadyNextEnemy;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, 0x15); // check for enemy object => $15
    if (e->c) goto ReadyNextEnemy;
    smb_compare(e, e->a, Lakitu);
    if (e->z) goto ReadyNextEnemy;
    smb_compare(e, e->a, PiranhaPlant);
    if (e->z) goto ReadyNextEnemy;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyOffscrBitsMasked + e->x)));
    if ((!e->z)) goto ReadyNextEnemy;
    smb_set(e, &e->a, (uint8_t)e->x); // get second enemy object's bounding box offset
    smb_shl(e, &e->a, 1); // multiply by four, then add four
    smb_shl(e, &e->a, 1);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x04);
    smb_set(e, &e->x, (uint8_t)e->a); // use as new contents of X
    smb_push_ret(e, 427); goto SprObjectCollisionCore; Return_427: // do collision detection using the two enemies here
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // use first enemy offset for X
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x01)); // use second enemy offset for Y
    if ((!e->c)) goto NoEnemyCollision;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->y))); // check both enemy states for d7 set
    smb_and(e, &e->a, (uint8_t)0b10000000);
    if ((!e->z)) goto YesEC;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_CollisionBits + e->y))); // load first enemy's collision-related bits
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SetBitsMask + e->x))); // check to see if bit connected to second enemy is
    if ((!e->z)) goto ReadyNextEnemy;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_CollisionBits + e->y)));
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SetBitsMask + e->x))); // if the bit is not set, set it now
    smb_write(e, (Enemy_CollisionBits + e->y), e->a);

YesEC: // react according to the nature of collision
    smb_push_ret(e, 428); goto ProcEnemyCollisions; Return_428:
    goto ReadyNextEnemy; // move onto next enemy slot

NoEnemyCollision:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_CollisionBits + e->y))); // load first enemy's collision-related bits
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ClearBitsMask + e->x))); // clear bit connected to second enemy
    smb_write(e, (Enemy_CollisionBits + e->y), e->a); // then move onto next enemy slot

ReadyNextEnemy:
    smb_pla(e); // get first enemy's bounding box offset from the stack
    smb_set(e, &e->y, (uint8_t)e->a); // use as Y again
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x01)); // get and decrement second enemy's object buffer offset
    smb_dec(e, &e->x);
    if ((!e->n)) goto ECLoop;

ExitECRoutine:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object buffer offset
    goto Return; // leave

//------------------------------------------------------------------------

ProcEnemyCollisions:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->y))); // check both enemy states for d5 set
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_and(e, &e->a, (uint8_t)0b00100000); // if d5 is set in either state, or both, branch
    if ((!e->z)) goto ExitProcessEColl;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_compare(e, e->a, 0x06); // if second enemy state < $06, branch elsewhere
    if ((!e->c)) goto ProcSecondEnemyColl;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check second enemy identifier for hammer bro
    smb_compare(e, e->a, HammerBro); // if hammer bro found in alt state, branch to leave
    if (e->z) goto ExitProcessEColl;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->y))); // check first enemy state for d7 set
    smb_shl(e, &e->a, 1);
    if ((!e->c)) goto ShellCollisions;
    smb_set(e, &e->a, (uint8_t)0x06);
    smb_push_ret(e, 429); goto SetupFloateyNumber; Return_429: // award 1000 points for killing enemy
    smb_push_ret(e, 430); goto ShellOrBlockDefeat; Return_430: // then kill enemy, then load
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x01)); // original offset of second enemy

ShellCollisions:
    smb_set(e, &e->a, (uint8_t)e->y); // move Y to X
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_push_ret(e, 431); goto ShellOrBlockDefeat; Return_431: // kill second enemy
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ShellChainCounter + e->x))); // get chain counter for shell
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x04); // add four to get appropriate point offset
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x01));
    smb_push_ret(e, 432); goto SetupFloateyNumber; Return_432: // award appropriate number of points for second enemy
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // load original offset of first enemy
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(ShellChainCounter + e->x), &tmp); smb_inc(e, p_tmp); } // increment chain counter for additional enemies

ExitProcessEColl:
    goto Return; // leave!!!

//------------------------------------------------------------------------

ProcSecondEnemyColl:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->y))); // if first enemy state < $06, branch elsewhere
    smb_compare(e, e->a, 0x06);
    if ((!e->c)) goto MoveEOfs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->y))); // check first enemy identifier for hammer bro
    smb_compare(e, e->a, HammerBro); // if hammer bro found in alt state, branch to leave
    if (e->z) goto ExitProcessEColl;
    smb_push_ret(e, 433); goto ShellOrBlockDefeat; Return_433: // otherwise, kill first enemy
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x01));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ShellChainCounter + e->y))); // get chain counter for shell
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x04); // add four to get appropriate point offset
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    smb_push_ret(e, 434); goto SetupFloateyNumber; Return_434: // award appropriate number of points for first enemy
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x01)); // load original offset of second enemy
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(ShellChainCounter + e->x), &tmp); smb_inc(e, p_tmp); } // increment chain counter for additional enemies
    goto Return; // leave!!!

//------------------------------------------------------------------------

MoveEOfs:
    smb_set(e, &e->a, (uint8_t)e->y); // move Y ($01) to X
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_push_ret(e, 435); goto EnemyTurnAround; Return_435: // do the sub here using value from $01
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // then do it again using value from $08

EnemyTurnAround:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check for specific enemies
    smb_compare(e, e->a, PiranhaPlant);
    if (e->z) goto ExTA;
    smb_compare(e, e->a, Lakitu);
    if (e->z) goto ExTA;
    smb_compare(e, e->a, HammerBro);
    if (e->z) goto ExTA;
    smb_compare(e, e->a, Spiny);
    if (e->z) goto RXSpd;
    smb_compare(e, e->a, GreenParatroopaJump);
    if (e->z) goto RXSpd;
    smb_compare(e, e->a, 0x07);
    if (e->c) goto ExTA;

RXSpd: // load horizontal speed
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Speed + e->x)));
    smb_xor(e, &e->a, (uint8_t)0xff); // get two's compliment for horizontal speed
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_inc(e, &e->y);
    smb_write(e, (Enemy_X_Speed + e->x), e->y); // store as new horizontal speed
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_MovingDir + e->x)));
    smb_xor(e, &e->a, (uint8_t)0b00000011); // invert moving direction and store, then leave
    smb_write(e, (Enemy_MovingDir + e->x), e->a); // thus effectively turning the enemy around

ExTA: // leave!!!
    goto Return;

//------------------------------------------------------------------------

LargePlatformCollision:
    smb_set(e, &e->a, (uint8_t)0xff); // save value here
    smb_write(e, (PlatformCollisionFlag + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // check master timer control
    if ((!e->z)) goto ExLPC;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // if d7 set in object state,
    if (e->n) goto ExLPC;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, 0x24); // check enemy object identifier for
    if ((!e->z)) goto ChkForPlayerC_LargeP;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_set(e, &e->x, (uint8_t)e->a); // set state as enemy offset here
    smb_push_ret(e, 436); goto ChkForPlayerC_LargeP; Return_436: // perform code with state offset, then original offset, in X

ChkForPlayerC_LargeP:
    smb_push_ret(e, 437); goto CheckPlayerVertical; Return_437: // figure out if player is below a certain point
    if (e->c) goto ExLPC;
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_push_ret(e, 438); goto GetEnemyBoundBoxOfsArg; Return_438: // get bounding box offset in Y
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // store vertical coordinate in
    smb_write(e, 0x00, e->a); // temp variable for now
    smb_set(e, &e->a, (uint8_t)e->x); // send offset we're on to the stack
    smb_pha(e);
    smb_push_ret(e, 439); goto PlayerCollisionCore; Return_439: // do player-to-platform collision detection
    smb_pla(e); // retrieve offset from the stack
    smb_set(e, &e->x, (uint8_t)e->a);
    if ((!e->c)) goto ExLPC;
    smb_push_ret(e, 440); goto ProcLPlatCollisions; Return_440: // otherwise collision, perform sub

ExLPC: // get enemy object buffer offset and leave
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

SmallPlatformCollision:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // if master timer control set,
    if ((!e->z)) goto ExSPC;
    smb_write(e, (PlatformCollisionFlag + e->x), e->a); // otherwise initialize collision flag
    smb_push_ret(e, 441); goto CheckPlayerVertical; Return_441: // do a sub to see if player is below a certain point
    if (e->c) goto ExSPC;
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, 0x00, e->a); // load counter here for 2 bounding boxes

ChkSmallPlatLoop:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object offset
    smb_push_ret(e, 442); goto GetEnemyBoundBoxOfs; Return_442: // get bounding box offset in Y
    smb_and(e, &e->a, (uint8_t)0b00000010); // if d1 of offscreen lower nybble bits was set
    if ((!e->z)) goto ExSPC;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_UL_YPos + e->y))); // check top of platform's bounding box for being
    smb_compare(e, e->a, 0x20); // above a specific point
    if ((!e->c)) goto MoveBoundBox;
    smb_push_ret(e, 443); goto PlayerCollisionCore; Return_443: // otherwise, perform player-to-platform collision detection
    if (e->c) goto ProcSPlatCollisions;

MoveBoundBox:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_UL_YPos + e->y))); // move bounding box vertical coordinates
    e->c = (uint8_t)0; // 128 pixels downwards
    smb_add(e, &e->a, (uint8_t)0x80);
    smb_write(e, (BoundingBox_UL_YPos + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_DR_YPos + e->y)));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x80);
    smb_write(e, (BoundingBox_DR_YPos + e->y), e->a);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_dec(e, p_tmp); } // decrement counter we set earlier
    if ((!e->z)) goto ChkSmallPlatLoop;

ExSPC: // get enemy object buffer offset, then leave
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

ProcSPlatCollisions:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // return enemy object buffer offset to X, then continue

ProcLPlatCollisions:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_DR_YPos + e->y))); // get difference by subtracting the top
    e->c = (uint8_t)1; // of the player's bounding box from the bottom
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BoundingBox_UL_YPos)); // of the platform's bounding box
    smb_compare(e, e->a, 0x04); // if difference too large or negative,
    if (e->c) goto ChkForTopCollision;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Speed)); // check to see if player's vertical speed is moving down
    if ((!e->n)) goto ChkForTopCollision;
    smb_set(e, &e->a, (uint8_t)0x01); // otherwise, set vertical
    smb_write(e, Player_Y_Speed, e->a); // speed of player to kill jump

ChkForTopCollision:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BoundingBox_DR_YPos)); // get difference by subtracting the top
    e->c = (uint8_t)1; // of the platform's bounding box from the bottom
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_UL_YPos + e->y))); // of the player's bounding box
    smb_compare(e, e->a, 0x06);
    if (e->c) goto PlatformSideCollisions;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Speed));
    if (e->n) goto PlatformSideCollisions;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // get saved bounding box counter from earlier
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->y, 0x2b); // if either of the two small platform objects are found,
    if (e->z) goto SetCollisionFlag;
    smb_compare(e, e->y, 0x2c); // as contents of collision flag
    if (e->z) goto SetCollisionFlag;
    smb_set(e, &e->a, (uint8_t)e->x); // otherwise use enemy object buffer offset

SetCollisionFlag:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object buffer offset
    smb_write(e, (PlatformCollisionFlag + e->x), e->a); // save either bounding box counter or enemy offset here
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, Player_State, e->a); // set player state to normal then leave
    goto Return;

//------------------------------------------------------------------------

PlatformSideCollisions:
    smb_set(e, &e->a, (uint8_t)0x01); // set value here to indicate possible horizontal
    smb_write(e, 0x00, e->a); // collision on left side of platform
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BoundingBox_DR_XPos)); // get difference by subtracting platform's left edge
    e->c = (uint8_t)1; // from player's right edge
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_UL_XPos + e->y)));
    smb_compare(e, e->a, 0x08); // if difference close enough, skip all of this
    if ((!e->c)) goto SideC;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_inc(e, p_tmp); } // otherwise increment value set here for right side collision
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_DR_XPos + e->y))); // get difference by subtracting player's left edge
    e->c = (uint8_t)0; // from platform's right edge
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BoundingBox_UL_XPos));
    smb_compare(e, e->a, 0x09); // if difference not close enough, skip subroutine
    if (e->c) goto NoSideC;

SideC: // deal with horizontal collision
    smb_push_ret(e, 444); goto ImpedePlayerMove; Return_444:

NoSideC: // return with enemy object buffer offset
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

PositionPlayerOnS_Plat:
    smb_set(e, &e->y, (uint8_t)e->a); // use bounding box counter saved in collision flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // for offset
    e->c = (uint8_t)0; // add positioning data using offset to the vertical
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PlayerPosSPlatData - 1) + e->y))); // coordinate
    goto Skip_8;

PositionPlayerOnVPlat:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get vertical coordinate
Skip_8:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->y, 0x0b); // if certain routine being executed on this frame,
    if (e->z) goto ExPlPos;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_HighPos + e->x)));
    smb_compare(e, e->y, 0x01); // if vertical high byte offscreen, skip this
    if ((!e->z)) goto ExPlPos;
    e->c = (uint8_t)1; // subtract 32 pixels from vertical coordinate
    smb_sub(e, &e->a, (uint8_t)0x20); // for the player object's height
    smb_write(e, Player_Y_Position, e->a); // save as player's new vertical coordinate
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_sub(e, &e->a, (uint8_t)0x00); // subtract borrow and store as player's
    smb_write(e, Player_Y_HighPos, e->a); // new vertical high byte
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, Player_Y_Speed, e->a); // initialize vertical speed and low byte of force
    smb_write(e, Player_Y_MoveForce, e->a); // and then leave

ExPlPos:
    goto Return;

//------------------------------------------------------------------------

CheckPlayerVertical:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_OffscreenBits)); // if player object is completely offscreen
    smb_compare(e, e->a, 0xf0); // vertically, leave this routine
    if (e->c) goto ExCPV;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos)); // if player high vertical byte is not
    smb_dec(e, &e->y); // within the screen, leave this routine
    if ((!e->z)) goto ExCPV;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // if on the screen, check to see how far down
    smb_compare(e, e->a, 0xd0); // the player is vertically

ExCPV:
    goto Return;

//------------------------------------------------------------------------

GetEnemyBoundBoxOfs:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object buffer offset

GetEnemyBoundBoxOfsArg:
    smb_shl(e, &e->a, 1); // multiply A by four, then add four
    smb_shl(e, &e->a, 1); // to skip player's bounding box
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x04);
    smb_set(e, &e->y, (uint8_t)e->a); // send to Y
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_OffscreenBits)); // get offscreen bits for enemy object
    smb_and(e, &e->a, (uint8_t)0b00001111); // save low nybble
    smb_compare(e, e->a, 0b00001111); // check for all bits set
    goto Return;

//------------------------------------------------------------------------

PlayerBGCollision:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)DisableCollisionDet)); // if collision detection disabled flag set,
    if ((!e->z)) goto ExPBGCol;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->a, 0x0b); // if running routine #11 or $0b
    if (e->z) goto ExPBGCol;
    smb_compare(e, e->a, 0x04);
    if ((!e->c)) goto ExPBGCol;
    smb_set(e, &e->a, (uint8_t)0x01); // load default player state for swimming
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SwimmingFlag)); // if swimming flag set,
    if ((!e->z)) goto SetPSte;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_State)); // if player in normal state,
    if (e->z) goto SetFallS;
    smb_compare(e, e->a, 0x03);
    if ((!e->z)) goto ChkOnScr;

SetFallS: // load default player state for falling
    smb_set(e, &e->a, (uint8_t)0x02);

SetPSte: // set whatever player state is appropriate
    smb_write(e, Player_State, e->a);

ChkOnScr:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos));
    smb_compare(e, e->a, 0x01); // check player's vertical high byte for still on the screen
    if ((!e->z)) goto ExPBGCol;
    smb_set(e, &e->a, (uint8_t)0xff);
    smb_write(e, Player_CollisionBits, e->a); // initialize player's collision flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    smb_compare(e, e->a, 0xcf); // check player's vertical coordinate
    if ((!e->c)) goto ChkCollSize;

ExPBGCol: // otherwise leave
    goto Return;

//------------------------------------------------------------------------

ChkCollSize:
    smb_set(e, &e->y, (uint8_t)0x02); // load default offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CrouchingFlag));
    if ((!e->z)) goto GBBAdr;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerSize));
    if ((!e->z)) goto GBBAdr;
    smb_dec(e, &e->y); // otherwise decrement offset for big player not crouching
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SwimmingFlag));
    if ((!e->z)) goto GBBAdr;
    smb_dec(e, &e->y); // otherwise decrement offset

GBBAdr: // get value using offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BlockBufferAdderData + e->y)));
    smb_write(e, 0xeb, e->a); // store value here
    smb_set(e, &e->y, (uint8_t)e->a); // put value into Y, as offset for block buffer routine
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)PlayerSize)); // get player's size as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CrouchingFlag));
    if (e->z) goto HeadChk;
    smb_inc(e, &e->x); // otherwise increment size as offset

HeadChk: // get player's vertical coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    smb_compare(e, e->a, smb_read(e, (uint16_t)(PlayerBGUpperExtent + e->x))); // compare with upper extent value based on offset
    if ((!e->c)) goto DoFootCheck;
    smb_push_ret(e, 445); goto BlockBufferColli_Head; Return_445: // do player-to-bg collision detection on top of
    if (e->z) goto DoFootCheck;
    smb_push_ret(e, 446); goto CheckForCoinMTiles; Return_446: // check to see if player touched coin with their head
    if (e->c) goto AwardTouchedCoin;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_Y_Speed)); // check player's vertical speed
    if ((!e->n)) goto DoFootCheck;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x04)); // check lower nybble of vertical coordinate returned
    smb_compare(e, e->y, 0x04); // from collision detection routine
    if ((!e->c)) goto DoFootCheck;
    smb_push_ret(e, 447); goto CheckForSolidMTiles; Return_447: // check to see what player's head bumped on
    if (e->c) goto SolidOrClimb;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType)); // otherwise check area type
    if (e->z) goto NYSpd;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)BlockBounceTimer)); // if block bounce timer not expired,
    if ((!e->z)) goto NYSpd;
    smb_push_ret(e, 448); goto PlayerHeadCollision; Return_448: // otherwise do a sub to process collision
    goto DoFootCheck; // jump ahead to skip these other parts here

SolidOrClimb:
    smb_compare(e, e->a, 0x26); // if climbing metatile,
    if (e->z) goto NYSpd;
    smb_set(e, &e->a, (uint8_t)Sfx_Bump);
    smb_write(e, Square1SoundQueue, e->a); // otherwise load bump sound

NYSpd: // set player's vertical speed to nullify
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, Player_Y_Speed, e->a); // jump or swim

DoFootCheck:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0xeb)); // get block buffer adder offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    smb_compare(e, e->a, 0xcf); // check to see how low player is
    if (e->c) goto DoPlayerSideCheck;
    smb_push_ret(e, 449); goto BlockBufferColli_Feet; Return_449: // do player-to-bg collision detection on bottom left of player
    smb_push_ret(e, 450); goto CheckForCoinMTiles; Return_450: // check to see if player touched coin with their left foot
    if (e->c) goto AwardTouchedCoin;
    smb_pha(e); // save bottom left metatile to stack
    smb_push_ret(e, 451); goto BlockBufferColli_Feet; Return_451: // do player-to-bg collision detection on bottom right of player
    smb_write(e, 0x00, e->a); // save bottom right metatile here
    smb_pla(e);
    smb_write(e, 0x01, e->a); // pull bottom left metatile and save here
    if ((!e->z)) goto ChkFootMTile;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // otherwise check for anything in bottom right metatile
    if (e->z) goto DoPlayerSideCheck;
    smb_push_ret(e, 452); goto CheckForCoinMTiles; Return_452: // check to see if player touched coin with their right foot
    if ((!e->c)) goto ChkFootMTile;

AwardTouchedCoin:
    goto HandleCoinMetatile; // follow the code to erase coin and award to player 1 coin

ChkFootMTile:
    smb_push_ret(e, 453); goto CheckForClimbMTiles; Return_453: // check to see if player landed on climbable metatiles
    if (e->c) goto DoPlayerSideCheck;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_Y_Speed)); // check player's vertical speed
    if (e->n) goto DoPlayerSideCheck;
    smb_compare(e, e->a, 0xc5);
    if ((!e->z)) goto ContChk;
    goto HandleAxeMetatile; // otherwise jump to set modes of operation

ContChk: // do sub to check for hidden coin or 1-up blocks
    smb_push_ret(e, 454); goto ChkInvisibleMTiles; Return_454:
    if (e->z) goto DoPlayerSideCheck;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)JumpspringAnimCtrl)); // if jumpspring animating right now,
    if ((!e->z)) goto InitSteP;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x04)); // check lower nybble of vertical coordinate returned
    smb_compare(e, e->y, 0x05); // from collision detection routine
    if ((!e->c)) goto LandPlyr;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_MovingDir));
    smb_write(e, 0x00, e->a); // use player's moving direction as temp variable
    goto ImpedePlayerMove; // jump to impede player's movement in that direction

LandPlyr: // do sub to check for jumpspring metatiles and deal with it
    smb_push_ret(e, 455); goto ChkForLandJumpSpring; Return_455:
    smb_set(e, &e->a, (uint8_t)0xf0);
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // mask out lower nybble of player's vertical position
    smb_write(e, Player_Y_Position, e->a); // and store as new vertical position to land player properly
    smb_push_ret(e, 456); goto HandlePipeEntry; Return_456: // do sub to process potential pipe entry
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, Player_Y_Speed, e->a); // initialize vertical speed and fractional
    smb_write(e, Player_Y_MoveForce, e->a); // movement force to stop player's vertical movement
    smb_write(e, StompChainCounter, e->a); // initialize enemy stomp counter

InitSteP:
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, Player_State, e->a); // set player's state to normal

DoPlayerSideCheck:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0xeb)); // get block buffer adder offset
    smb_inc(e, &e->y);
    smb_inc(e, &e->y); // increment offset 2 bytes to use adders for side collisions
    smb_set(e, &e->a, (uint8_t)0x02); // set value here to be used as counter
    smb_write(e, 0x00, e->a);

SideCheckLoop:
    smb_inc(e, &e->y); // move onto the next one
    smb_write(e, 0xeb, e->y); // store it
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    smb_compare(e, e->a, 0x20); // check player's vertical position
    if ((!e->c)) goto BHalf;
    smb_compare(e, e->a, 0xe4);
    if (e->c) goto ExSCH;
    smb_push_ret(e, 457); goto BlockBufferColli_Side; Return_457: // do player-to-bg collision detection on one half of player
    if (e->z) goto BHalf;
    smb_compare(e, e->a, 0x1c); // otherwise check for pipe metatiles
    if (e->z) goto BHalf;
    smb_compare(e, e->a, 0x6b);
    if (e->z) goto BHalf;
    smb_push_ret(e, 458); goto CheckForClimbMTiles; Return_458: // do sub to see if player bumped into anything climbable
    if ((!e->c)) goto CheckSideMTiles;

BHalf: // load block adder offset
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0xeb));
    smb_inc(e, &e->y); // increment it
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // get player's vertical position
    smb_compare(e, e->a, 0x08);
    if ((!e->c)) goto ExSCH;
    smb_compare(e, e->a, 0xd0);
    if (e->c) goto ExSCH;
    smb_push_ret(e, 459); goto BlockBufferColli_Side; Return_459: // do player-to-bg collision detection on other half of player
    if ((!e->z)) goto CheckSideMTiles;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_dec(e, p_tmp); } // otherwise decrement counter
    if ((!e->z)) goto SideCheckLoop;

ExSCH: // leave
    goto Return;

//------------------------------------------------------------------------

CheckSideMTiles:
    smb_push_ret(e, 460); goto ChkInvisibleMTiles; Return_460: // check for hidden or coin 1-up blocks
    if (e->z) goto ExCSM;
    smb_push_ret(e, 461); goto CheckForClimbMTiles; Return_461: // check for climbable metatiles
    if ((!e->c)) goto ContSChk;
    goto HandleClimbing; // otherwise jump to handle climbing

ContSChk: // check to see if player touched coin
    smb_push_ret(e, 462); goto CheckForCoinMTiles; Return_462:
    if (e->c) goto HandleCoinMetatile;
    smb_push_ret(e, 463); goto ChkJumpspringMetatiles; Return_463: // check for jumpspring metatiles
    if ((!e->c)) goto ChkPBtm;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)JumpspringAnimCtrl)); // otherwise check jumpspring animation control
    if ((!e->z)) goto ExCSM;
    goto StopPlayerMove; // otherwise jump to impede player's movement

ChkPBtm: // get player's state
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_State));
    smb_compare(e, e->y, 0x00); // check for player's state set to normal
    if ((!e->z)) goto StopPlayerMove;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)PlayerFacingDir)); // get player's facing direction
    smb_dec(e, &e->y);
    if ((!e->z)) goto StopPlayerMove;
    smb_compare(e, e->a, 0x6c); // otherwise check for pipe metatiles
    if (e->z) goto PipeDwnS;
    smb_compare(e, e->a, 0x1f); // if collided with water pipe (bottom), continue
    if ((!e->z)) goto StopPlayerMove;

PipeDwnS: // check player's attributes
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_SprAttrib));
    if ((!e->z)) goto PlyrPipe;
    smb_set(e, &e->y, (uint8_t)Sfx_PipeDown_Injury);
    smb_write(e, Square1SoundQueue, e->y); // otherwise load pipedown/injury sound

PlyrPipe:
    smb_or(e, &e->a, (uint8_t)0b00100000);
    smb_write(e, Player_SprAttrib, e->a); // set background priority bit in player attributes
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position));
    smb_and(e, &e->a, (uint8_t)0b00001111); // get lower nybble of player's horizontal coordinate
    if (e->z) goto ChkGERtn;
    smb_set(e, &e->y, (uint8_t)0x00); // set default offset for timer setting data
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_PageLoc)); // load page location for left side of screen
    if (e->z) goto SetCATmr;
    smb_inc(e, &e->y); // otherwise increment offset

SetCATmr: // set timer for change of area as appropriate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaChangeTimerData + e->y)));
    smb_write(e, ChangeAreaTimer, e->a);

ChkGERtn: // get number of game engine routine running
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->a, 0x07);
    if (e->z) goto ExCSM;
    smb_compare(e, e->a, 0x08); // player control routine, go ahead and branch to leave
    if ((!e->z)) goto ExCSM;
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, GameEngineSubroutine, e->a); // otherwise set sideways pipe entry routine to run
    goto Return; // and leave

//------------------------------------------------------------------------

StopPlayerMove:
    smb_push_ret(e, 464); goto ImpedePlayerMove; Return_464: // stop player's movement

ExCSM: // leave
    goto Return;

//------------------------------------------------------------------------

HandleCoinMetatile:
    smb_push_ret(e, 465); goto ErACM; Return_465: // do sub to erase coin metatile from block buffer
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)CoinTallyFor1Ups, &tmp); smb_inc(e, p_tmp); } // increment coin tally used for 1-up blocks
    goto GiveOneCoin; // update coin amount and tally on the screen

HandleAxeMetatile:
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, OperMode_Task, e->a); // reset secondary mode
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, OperMode, e->a); // set primary mode to autoctrl mode
    smb_set(e, &e->a, (uint8_t)0x18);
    smb_write(e, Player_X_Speed, e->a); // set horizontal speed and continue to erase axe metatile

ErACM: // load vertical high nybble offset for block buffer
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x02));
    smb_set(e, &e->a, (uint8_t)0x00); // load blank metatile
    smb_write(e, (smb_w(e, (uint16_t)0x06) + e->y), e->a); // store to remove old contents from block buffer
    goto RemoveCoin_Axe; // update the screen accordingly

HandleClimbing:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x04)); // check low nybble of horizontal coordinate returned from
    smb_compare(e, e->y, 0x06); // collision detection routine against certain values, this
    if ((!e->c)) goto ExHC;
    smb_compare(e, e->y, 0x0a); // than 16 pixels
    if ((!e->c)) goto ChkForFlagpole;

ExHC: // leave if too far left or too far right
    goto Return;

//------------------------------------------------------------------------

ChkForFlagpole:
    smb_compare(e, e->a, 0x24); // check climbing metatiles
    if (e->z) goto FlagpoleCollision;
    smb_compare(e, e->a, 0x25);
    if ((!e->z)) goto VineCollision;

FlagpoleCollision:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->a, 0x05); // check for end-of-level routine running
    if (e->z) goto PutPlayerOnVine;
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, PlayerFacingDir, e->a); // set player's facing direction to right
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)ScrollLock, &tmp); smb_inc(e, p_tmp); } // set scroll lock flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->a, 0x04); // check for flagpole slide routine running
    if (e->z) goto RunFR;
    smb_set(e, &e->a, (uint8_t)BulletBill_CannonVar); // load identifier for bullet bills (cannon variant)
    smb_push_ret(e, 466); goto KillEnemies; Return_466: // get rid of them
    smb_set(e, &e->a, (uint8_t)Silence);
    smb_write(e, EventMusicQueue, e->a); // silence music
    smb_shr(e, &e->a, 1);
    smb_write(e, FlagpoleSoundQueue, e->a); // load flagpole sound into flagpole sound queue
    smb_set(e, &e->x, (uint8_t)0x04); // start at end of vertical coordinate data
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position));
    smb_write(e, FlagpoleCollisionYPos, e->a); // store player's vertical coordinate here to be used later

ChkFlagpoleYPosLoop:
    smb_compare(e, e->a, smb_read(e, (uint16_t)(FlagpoleYPosData + e->x))); // compare with current vertical coordinate data
    if (e->c) goto MtchF;
    smb_dec(e, &e->x); // otherwise decrement offset to use
    if ((!e->z)) goto ChkFlagpoleYPosLoop;

MtchF: // store offset here to be used later
    smb_write(e, FlagpoleScore, e->x);

RunFR:
    smb_set(e, &e->a, (uint8_t)0x04);
    smb_write(e, GameEngineSubroutine, e->a); // set value to run flagpole slide routine
    goto PutPlayerOnVine; // jump to end of climbing code

VineCollision:
    smb_compare(e, e->a, 0x26); // check for climbing metatile used on vines
    if ((!e->z)) goto PutPlayerOnVine;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Position)); // check player's vertical coordinate
    smb_compare(e, e->a, 0x20); // for being in status bar area
    if (e->c) goto PutPlayerOnVine;
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, GameEngineSubroutine, e->a); // otherwise set to run autoclimb routine next frame

PutPlayerOnVine:
    smb_set(e, &e->a, (uint8_t)0x03); // set player state to climbing
    smb_write(e, Player_State, e->a);
    smb_set(e, &e->a, (uint8_t)0x00); // nullify player's horizontal speed
    smb_write(e, Player_X_Speed, e->a); // and fractional horizontal movement force
    smb_write(e, Player_X_MoveForce, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // get player's horizontal coordinate
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_X_Pos)); // subtract from left side horizontal coordinate
    smb_compare(e, e->a, 0x10);
    if (e->c) goto SetVXPl;
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, PlayerFacingDir, e->a); // otherwise force player to face left

SetVXPl: // get current facing direction, use as offset
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)PlayerFacingDir));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x06)); // get low byte of block buffer address
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1); // move low nybble to high
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((ClimbXPosAdder - 1) + e->y))); // add pixels depending on facing direction
    smb_write(e, Player_X_Position, e->a); // store as player's horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x06)); // get low byte of block buffer address again
    if ((!e->z)) goto ExPVne;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenRight_PageLoc)); // load page location of right side of screen
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((ClimbPLocAdder - 1) + e->y))); // add depending on facing location
    smb_write(e, Player_PageLoc, e->a); // store as player's page location

ExPVne: // finally, we're done!
    goto Return;

//------------------------------------------------------------------------

ChkInvisibleMTiles:
    smb_compare(e, e->a, 0x5f); // check for hidden coin block
    if (e->z) goto ExCInvT;
    smb_compare(e, e->a, 0x60); // check for hidden 1-up block

ExCInvT: // leave with zero flag set if either found
    goto Return;

//------------------------------------------------------------------------

ChkForLandJumpSpring:
    smb_push_ret(e, 467); goto ChkJumpspringMetatiles; Return_467: // do sub to check if player landed on jumpspring
    if ((!e->c)) goto ExCJSp;
    smb_set(e, &e->a, (uint8_t)0x70);
    smb_write(e, VerticalForce, e->a); // otherwise set vertical movement force for player
    smb_set(e, &e->a, (uint8_t)0xf9);
    smb_write(e, JumpspringForce, e->a); // set default jumpspring force
    smb_set(e, &e->a, (uint8_t)0x03);
    smb_write(e, JumpspringTimer, e->a); // set jumpspring timer to be used later
    smb_shr(e, &e->a, 1);
    smb_write(e, JumpspringAnimCtrl, e->a); // set jumpspring animation control to start animating

ExCJSp: // and leave
    goto Return;

//------------------------------------------------------------------------

ChkJumpspringMetatiles:
    smb_compare(e, e->a, 0x67); // check for top jumpspring metatile
    if (e->z) goto JSFnd;
    smb_compare(e, e->a, 0x68); // check for bottom jumpspring metatile
    e->c = (uint8_t)0; // clear carry flag
    if ((!e->z)) goto NoJSFnd;

JSFnd: // set carry if found
    e->c = (uint8_t)1;

NoJSFnd: // leave
    goto Return;

//------------------------------------------------------------------------

HandlePipeEntry:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Up_Down_Buttons)); // check saved controller bits from earlier
    smb_and(e, &e->a, (uint8_t)0b00000100); // for pressing down
    if (e->z) goto ExPipeE;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_compare(e, e->a, 0x11); // check right foot metatile for warp pipe right metatile
    if ((!e->z)) goto ExPipeE;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01));
    smb_compare(e, e->a, 0x10); // check left foot metatile for warp pipe left metatile
    if ((!e->z)) goto ExPipeE;
    smb_set(e, &e->a, (uint8_t)0x30);
    smb_write(e, ChangeAreaTimer, e->a); // set timer for change of area
    smb_set(e, &e->a, (uint8_t)0x03);
    smb_write(e, GameEngineSubroutine, e->a); // set to run vertical pipe entry routine on next frame
    smb_set(e, &e->a, (uint8_t)Sfx_PipeDown_Injury);
    smb_write(e, Square1SoundQueue, e->a); // load pipedown/injury sound
    smb_set(e, &e->a, (uint8_t)0b00100000);
    smb_write(e, Player_SprAttrib, e->a); // set background priority bit in player's attributes
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WarpZoneControl)); // check warp zone control
    if (e->z) goto ExPipeE;
    smb_and(e, &e->a, (uint8_t)0b00000011); // mask out all but 2 LSB
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1); // multiply by four
    smb_set(e, &e->x, (uint8_t)e->a); // save as offset to warp zone numbers (starts at left pipe)
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // get player's horizontal position
    smb_compare(e, e->a, 0x60);
    if ((!e->c)) goto GetWNum;
    smb_inc(e, &e->x); // otherwise increment for middle pipe
    smb_compare(e, e->a, 0xa0);
    if ((!e->c)) goto GetWNum;
    smb_inc(e, &e->x); // otherwise increment for last pipe

GetWNum: // get warp zone numbers
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(WarpZoneNumbers + e->x)));
    smb_dec(e, &e->y); // decrement for use as world number
    smb_write(e, WorldNumber, e->y); // store as world number and offset
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(WorldAddrOffsets + e->y))); // get offset to where this world's area offsets are
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaAddrOffsets + e->x))); // get area offset based on world offset
    smb_write(e, AreaPointer, e->a); // store area offset here to be used to change areas
    smb_set(e, &e->a, (uint8_t)Silence);
    smb_write(e, EventMusicQueue, e->a); // silence music
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, EntrancePage, e->a); // initialize starting page number
    smb_write(e, AreaNumber, e->a); // initialize area number used for area address offset
    smb_write(e, LevelNumber, e->a); // initialize level number used for world display
    smb_write(e, AltEntranceControl, e->a); // initialize mode of entry
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Hidden1UpFlag, &tmp); smb_inc(e, p_tmp); } // set flag for hidden 1-up blocks
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)FetchNewGameTimerFlag, &tmp); smb_inc(e, p_tmp); } // set flag to load new game timer

ExPipeE: // leave!!!
    goto Return;

//------------------------------------------------------------------------

ImpedePlayerMove:
    smb_set(e, &e->a, (uint8_t)0x00); // initialize value here
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_X_Speed)); // get player's horizontal speed
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x00)); // check value set earlier for
    smb_dec(e, &e->x); // left side collision
    if ((!e->z)) goto RImpd;
    smb_inc(e, &e->x); // return value to X
    smb_compare(e, e->y, 0x00); // if player moving to the left,
    if (e->n) goto ExIPM;
    smb_set(e, &e->a, (uint8_t)0xff); // otherwise load A with value to be used later
    goto NXSpd; // and jump to affect movement

RImpd: // return $02 to X
    smb_set(e, &e->x, (uint8_t)0x02);
    smb_compare(e, e->y, 0x01); // if player moving to the right,
    if ((!e->n)) goto ExIPM;
    smb_set(e, &e->a, (uint8_t)0x01); // otherwise load A with value to be used here

NXSpd:
    smb_set(e, &e->y, (uint8_t)0x10);
    smb_write(e, SideCollisionTimer, e->y); // set timer of some sort
    smb_set(e, &e->y, (uint8_t)0x00);
    smb_write(e, Player_X_Speed, e->y); // nullify player's horizontal speed
    smb_compare(e, e->a, 0x00); // if value set in A not set to $ff,
    if ((!e->n)) goto PlatF;
    smb_dec(e, &e->y); // otherwise decrement Y now

PlatF: // store Y as high bits of horizontal adder
    smb_write(e, 0x00, e->y);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // add contents of A to player's horizontal
    smb_write(e, Player_X_Position, e->a); // position to move player left or right
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc));
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // add high bits and carry to
    smb_write(e, Player_PageLoc, e->a); // page location if necessary

ExIPM: // invert contents of X
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_xor(e, &e->a, (uint8_t)0xff);
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_CollisionBits)); // mask out bit that was set here
    smb_write(e, Player_CollisionBits, e->a); // store to clear bit
    goto Return;

//------------------------------------------------------------------------

CheckForSolidMTiles:
    smb_push_ret(e, 468); goto GetMTileAttrib; Return_468: // find appropriate offset based on metatile's 2 MSB
    smb_compare(e, e->a, smb_read(e, (uint16_t)(SolidMTileUpperExt + e->x))); // compare current metatile with solid metatiles
    goto Return;

//------------------------------------------------------------------------

CheckForClimbMTiles:
    smb_push_ret(e, 469); goto GetMTileAttrib; Return_469: // find appropriate offset based on metatile's 2 MSB
    smb_compare(e, e->a, smb_read(e, (uint16_t)(ClimbMTileUpperExt + e->x))); // compare current metatile with climbable metatiles
    goto Return;

//------------------------------------------------------------------------

CheckForCoinMTiles:
    smb_compare(e, e->a, 0xc2); // check for regular coin
    if (e->z) goto CoinSd;
    smb_compare(e, e->a, 0xc3); // check for underwater coin
    if (e->z) goto CoinSd;
    e->c = (uint8_t)0; // otherwise clear carry and leave
    goto Return;

//------------------------------------------------------------------------

CoinSd:
    smb_set(e, &e->a, (uint8_t)Sfx_CoinGrab);
    smb_write(e, Square2SoundQueue, e->a); // load coin grab sound and leave
    goto Return;

//------------------------------------------------------------------------

GetMTileAttrib:
    smb_set(e, &e->y, (uint8_t)e->a); // save metatile value into Y
    smb_and(e, &e->a, (uint8_t)0b11000000); // mask out all but 2 MSB
    smb_shl(e, &e->a, 1);
    smb_rol(e, &e->a); // shift and rotate d7-d6 to d1-d0
    smb_rol(e, &e->a);
    smb_set(e, &e->x, (uint8_t)e->a); // use as offset for metatile data
    smb_set(e, &e->a, (uint8_t)e->y); // get original metatile value back

ExEBG: // leave
    goto Return;

//------------------------------------------------------------------------

EnemyToBGCollisionDet:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // check enemy state for d6 set
    smb_and(e, &e->a, (uint8_t)0b00100000);
    if ((!e->z)) goto ExEBG;
    smb_push_ret(e, 470); goto SubtEnemyYPos; Return_470: // otherwise, do a subroutine here
    if ((!e->c)) goto ExEBG;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->y, Spiny); // if enemy object is not spiny, branch elsewhere
    if ((!e->z)) goto DoIDCheckBGColl;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    smb_compare(e, e->a, 0x25); // if enemy vertical coordinate < 36 branch to leave
    if ((!e->c)) goto ExEBG;

DoIDCheckBGColl:
    smb_compare(e, e->y, GreenParatroopaJump); // check for some other enemy object
    if ((!e->z)) goto HBChk;
    goto EnemyJump; // otherwise jump elsewhere

HBChk: // check for hammer bro
    smb_compare(e, e->y, HammerBro);
    if ((!e->z)) goto CInvu;
    goto HammerBroBGColl; // otherwise jump elsewhere

CInvu: // if enemy object is spiny, branch
    smb_compare(e, e->y, Spiny);
    if (e->z) goto YesIn;
    smb_compare(e, e->y, PowerUpObject); // if special power-up object, branch
    if (e->z) goto YesIn;
    smb_compare(e, e->y, 0x07); // if enemy object =>$07, branch to leave
    if (e->c) goto ExEBGChk;

YesIn: // if enemy object < $07, or = $12 or $2e, do this sub
    smb_push_ret(e, 471); goto ChkUnderEnemy; Return_471:
    if ((!e->z)) goto HandleEToBGCollision;

NoEToBGCollision:
    goto ChkForRedKoopa; // otherwise skip and do something else

HandleEToBGCollision:
    smb_push_ret(e, 472); goto ChkForNonSolids; Return_472: // if something is underneath enemy, find out what
    if (e->z) goto NoEToBGCollision;
    smb_compare(e, e->a, 0x23);
    if ((!e->z)) goto LandEnemyProperly;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x02)); // get vertical coordinate used to find block
    smb_set(e, &e->a, (uint8_t)0x00); // store default blank metatile in that spot so we won't
    smb_write(e, (smb_w(e, (uint16_t)0x06) + e->y), e->a); // trigger this routine accidentally again
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, 0x15); // if enemy object => $15, branch ahead
    if (e->c) goto ChkToStunEnemies;
    smb_compare(e, e->a, Goomba); // if enemy object not goomba, branch ahead of this routine
    if ((!e->z)) goto GiveOEPoints;
    smb_push_ret(e, 473); goto KillEnemyAboveBlock; Return_473: // if enemy object IS goomba, do this sub

GiveOEPoints:
    smb_set(e, &e->a, (uint8_t)0x01); // award 100 points for hitting block beneath enemy
    smb_push_ret(e, 474); goto SetupFloateyNumber; Return_474:

ChkToStunEnemies:
    smb_compare(e, e->a, 0x09); // perform many comparisons on enemy object identifier
    if ((!e->c)) goto SetStun;
    smb_compare(e, e->a, 0x11); // if the enemy object identifier is equal to the values
    if (e->c) goto SetStun;
    smb_compare(e, e->a, 0x0a); // modified if not any of those values, note that piranha plant will
    if ((!e->c)) goto Demote;
    smb_compare(e, e->a, PiranhaPlant); // coordinate from previous addition, also these comparisons
    if ((!e->c)) goto SetStun;

Demote: // erase all but LSB, essentially turning enemy object
    smb_and(e, &e->a, (uint8_t)0b00000001);
    smb_write(e, (Enemy_ID + e->x), e->a); // into green or red koopa troopa to demote them

SetStun: // load enemy state
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_and(e, &e->a, (uint8_t)0b11110000); // save high nybble
    smb_or(e, &e->a, (uint8_t)0b00000010);
    smb_write(e, (Enemy_State + e->x), e->a); // set d1 of enemy state
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_Y_Position + e->x), &tmp); smb_dec(e, p_tmp); }
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Enemy_Y_Position + e->x), &tmp); smb_dec(e, p_tmp); } // subtract two pixels from enemy's vertical position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, Bloober); // check for bloober object
    if (e->z) goto SetWYSpd;
    smb_set(e, &e->a, (uint8_t)0xfd); // set default vertical speed
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType));
    if ((!e->z)) goto SetNotW;

SetWYSpd: // change the vertical speed
    smb_set(e, &e->a, (uint8_t)0xff);

SetNotW: // set vertical speed now
    smb_write(e, (Enemy_Y_Speed + e->x), e->a);
    smb_set(e, &e->y, (uint8_t)0x01);
    smb_push_ret(e, 475); goto PlayerEnemyDiff; Return_475: // get horizontal difference between player and enemy object
    if ((!e->n)) goto ChkBBill;
    smb_inc(e, &e->y); // increment Y if not

ChkBBill:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, BulletBill_CannonVar); // check for bullet bill (cannon variant)
    if (e->z) goto NoCDirF;
    smb_compare(e, e->a, BulletBill_FrenzyVar); // check for bullet bill (frenzy variant)
    if (e->z) goto NoCDirF;
    smb_write(e, (Enemy_MovingDir + e->x), e->y); // store as moving direction

NoCDirF: // decrement and use as offset
    smb_dec(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyBGCXSpdData + e->y))); // get proper horizontal speed
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // and store, then leave

ExEBGChk:
    goto Return;

//------------------------------------------------------------------------

LandEnemyProperly:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x04)); // check lower nybble of vertical coordinate saved earlier
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x08); // subtract eight pixels
    smb_compare(e, e->a, 0x05); // used to determine whether enemy landed from falling
    if (e->c) goto ChkForRedKoopa;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_and(e, &e->a, (uint8_t)0b01000000); // branch if d6 in enemy state is set
    if ((!e->z)) goto LandEnemyInitState;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_shl(e, &e->a, 1); // branch if d7 in enemy state is not set
    if ((!e->c)) goto ChkLandedEnemyState;

SChkA: // if lower nybble < $0d, d7 set but d6 not set, jump here
    goto DoEnemySideCheck;

ChkLandedEnemyState:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // if enemy in normal state, branch back to jump here
    if (e->z) goto SChkA;
    smb_compare(e, e->a, 0x05); // if in state used by spiny's egg
    if (e->z) goto ProcEnemyDirection;
    smb_compare(e, e->a, 0x03); // if already in state used by koopas and buzzy beetles
    if (e->c) goto ExSteChk;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // load enemy state again (why?)
    smb_compare(e, e->a, 0x02); // if not in $02 state (used by koopas and buzzy beetles)
    if ((!e->z)) goto ProcEnemyDirection;
    smb_set(e, &e->a, (uint8_t)0x10); // load default timer here
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check enemy identifier for spiny
    smb_compare(e, e->y, Spiny);
    if ((!e->z)) goto SetForStn;
    smb_set(e, &e->a, (uint8_t)0x00); // set timer for $00 if spiny

SetForStn: // set timer here
    smb_write(e, (EnemyIntervalTimer + e->x), e->a);
    smb_set(e, &e->a, (uint8_t)0x03); // set state here, apparently used to render
    smb_write(e, (Enemy_State + e->x), e->a); // upside-down koopas and buzzy beetles
    smb_push_ret(e, 476); goto EnemyLanding; Return_476: // then land it properly

ExSteChk: // then leave
    goto Return;

//------------------------------------------------------------------------

ProcEnemyDirection:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check enemy identifier for goomba
    smb_compare(e, e->a, Goomba); // branch if found
    if (e->z) goto LandEnemyInitState;
    smb_compare(e, e->a, Spiny); // check for spiny
    if ((!e->z)) goto InvtD;
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (Enemy_MovingDir + e->x), e->a); // send enemy moving to the right by default
    smb_set(e, &e->a, (uint8_t)0x08);
    smb_write(e, (Enemy_X_Speed + e->x), e->a); // set horizontal speed accordingly
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b00000111); // if timed appropriately, spiny will skip over
    if (e->z) goto LandEnemyInitState;

InvtD: // load 1 for enemy to face the left (inverted here)
    smb_set(e, &e->y, (uint8_t)0x01);
    smb_push_ret(e, 477); goto PlayerEnemyDiff; Return_477: // get horizontal difference between player and enemy
    if ((!e->n)) goto CNwCDir;
    smb_inc(e, &e->y); // if to the left, increment by one for enemy to face right (inverted)

CNwCDir:
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_compare(e, e->a, smb_read(e, (uint16_t)(Enemy_MovingDir + e->x))); // compare direction in A with current direction in memory
    if ((!e->z)) goto LandEnemyInitState;
    smb_push_ret(e, 478); goto ChkForBump_HammerBroJ; Return_478: // if equal, not facing in correct dir, do sub to turn around

LandEnemyInitState:
    smb_push_ret(e, 479); goto EnemyLanding; Return_479: // land enemy properly
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_and(e, &e->a, (uint8_t)0b10000000); // if d7 of enemy state is set, branch
    if ((!e->z)) goto NMovShellFallBit;
    smb_set(e, &e->a, (uint8_t)0x00); // otherwise initialize enemy state and leave
    smb_write(e, (Enemy_State + e->x), e->a); // note this will also turn spiny's egg into spiny
    goto Return;

//------------------------------------------------------------------------

NMovShellFallBit:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // nullify d6 of enemy state, save other bits
    smb_and(e, &e->a, (uint8_t)0b10111111); // and store, then leave
    smb_write(e, (Enemy_State + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

ChkForRedKoopa:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check for red koopa troopa $03
    smb_compare(e, e->a, RedKoopa);
    if ((!e->z)) goto Chk2MSBSt;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    if (e->z) goto ChkForBump_HammerBroJ;

Chk2MSBSt: // save enemy state into Y
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_shl(e, &e->a, 1); // check for d7 set
    if ((!e->c)) goto GetSteFromD;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_or(e, &e->a, (uint8_t)0b01000000); // set d6
    goto SetD6Ste; // jump ahead of this part

GetSteFromD: // load new enemy state with old as offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyBGCStateData + e->y)));

SetD6Ste: // set as new state
    smb_write(e, (Enemy_State + e->x), e->a);

DoEnemySideCheck:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // if enemy within status bar, branch to leave
    smb_compare(e, e->a, 0x20); // because there's nothing there that impedes movement
    if ((!e->c)) goto ExESdeC;
    smb_set(e, &e->y, (uint8_t)0x16); // start by finding block to the left of enemy ($00,$14)
    smb_set(e, &e->a, (uint8_t)0x02); // set value here in what is also used as
    smb_write(e, 0xeb, e->a); // OAM data offset

SdeCLoop: // check value
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xeb));
    smb_compare(e, e->a, smb_read(e, (uint16_t)(Enemy_MovingDir + e->x))); // compare value against moving direction
    if ((!e->z)) goto NextSdeC;
    smb_set(e, &e->a, (uint8_t)0x01); // set flag in A for save horizontal coordinate
    smb_push_ret(e, 480); goto BlockBufferChk_Enemy; Return_480: // find block to left or right of enemy object
    if (e->z) goto NextSdeC;
    smb_push_ret(e, 481); goto ChkForNonSolids; Return_481: // check for non-solid blocks
    if ((!e->z)) goto ChkForBump_HammerBroJ;

NextSdeC: // move to the next direction
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0xeb, &tmp); smb_dec(e, p_tmp); }
    smb_inc(e, &e->y);
    smb_compare(e, e->y, 0x18); // increment Y, loop only if Y < $18, thus we check
    if ((!e->c)) goto SdeCLoop;

ExESdeC:
    goto Return;

//------------------------------------------------------------------------

ChkForBump_HammerBroJ:
    smb_compare(e, e->x, 0x05); // check if we're on the special use slot
    if (e->z) goto NoBump;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // if enemy state d7 not set, branch
    smb_shl(e, &e->a, 1); // ahead and do not play sound
    if ((!e->c)) goto NoBump;
    smb_set(e, &e->a, (uint8_t)Sfx_Bump); // otherwise, play bump sound
    smb_write(e, Square1SoundQueue, e->a); // sound will never be played if branching from ChkForRedKoopa

NoBump: // check for hammer bro
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, 0x05);
    if ((!e->z)) goto InvEnemyDir;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, 0x00, e->a); // initialize value here for bitmask
    smb_set(e, &e->y, (uint8_t)0xfa); // load default vertical speed for jumping
    goto SetHJ; // jump to code that makes hammer bro jump

InvEnemyDir:
    goto RXSpd; // jump to turn the enemy around

PlayerEnemyDiff:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x))); // get distance between enemy object's
    e->c = (uint8_t)1; // horizontal coordinate and the player's
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Position)); // horizontal coordinate
    smb_write(e, 0x00, e->a); // and store here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->x)));
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_PageLoc)); // subtract borrow, then leave
    goto Return;

//------------------------------------------------------------------------

EnemyLanding:
    smb_push_ret(e, 482); goto InitVStf; Return_482: // do something here to vertical speed and something else
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x)));
    smb_and(e, &e->a, (uint8_t)0b11110000); // save high nybble of vertical coordinate, and
    smb_or(e, &e->a, (uint8_t)0b00001000); // set d3, then store, probably used to set enemy object
    smb_write(e, (Enemy_Y_Position + e->x), e->a); // neatly on whatever it's landing on
    goto Return;

//------------------------------------------------------------------------

SubtEnemyYPos:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // add 62 pixels to enemy object's
    e->c = (uint8_t)0; // vertical coordinate
    smb_add(e, &e->a, (uint8_t)0x3e);
    smb_compare(e, e->a, 0x44); // compare against a certain range
    goto Return; // and leave with flags set for conditional branch

//------------------------------------------------------------------------

EnemyJump:
    smb_push_ret(e, 483); goto SubtEnemyYPos; Return_483: // do a sub here
    if ((!e->c)) goto DoSide;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Speed + e->x)));
    e->c = (uint8_t)0; // add two to vertical speed
    smb_add(e, &e->a, (uint8_t)0x02);
    smb_compare(e, e->a, 0x03); // if green paratroopa not falling, branch ahead
    if ((!e->c)) goto DoSide;
    smb_push_ret(e, 484); goto ChkUnderEnemy; Return_484: // otherwise, check to see if green paratroopa is
    if (e->z) goto DoSide;
    smb_push_ret(e, 485); goto ChkForNonSolids; Return_485: // check for non-solid blocks
    if (e->z) goto DoSide;
    smb_push_ret(e, 486); goto EnemyLanding; Return_486: // change vertical coordinate and speed
    smb_set(e, &e->a, (uint8_t)0xfd);
    smb_write(e, (Enemy_Y_Speed + e->x), e->a); // make the paratroopa jump again

DoSide: // check for horizontal blockage, then leave
    goto DoEnemySideCheck;

HammerBroBGColl:
    smb_push_ret(e, 487); goto ChkUnderEnemy; Return_487: // check to see if hammer bro is standing on anything
    if (e->z) goto NoUnderHammerBro;
    smb_compare(e, e->a, 0x23); // check for blank metatile $23 and branch if not found
    if ((!e->z)) goto UnderHammerBro;

KillEnemyAboveBlock:
    smb_push_ret(e, 488); goto ShellOrBlockDefeat; Return_488: // do this sub to kill enemy
    smb_set(e, &e->a, (uint8_t)0xfc); // alter vertical speed of enemy and leave
    smb_write(e, (Enemy_Y_Speed + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

UnderHammerBro:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyFrameTimer + e->x))); // check timer used by hammer bro
    if ((!e->z)) goto NoUnderHammerBro;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_and(e, &e->a, (uint8_t)0b10001000); // save d7 and d3 from enemy state, nullify other bits
    smb_write(e, (Enemy_State + e->x), e->a); // and store
    smb_push_ret(e, 489); goto EnemyLanding; Return_489: // modify vertical coordinate, speed and something else
    goto DoEnemySideCheck; // then check for horizontal blockage and leave

NoUnderHammerBro:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // if hammer bro is not standing on anything, set d0
    smb_or(e, &e->a, (uint8_t)0x01); // in the enemy state to indicate jumping or falling, then leave
    smb_write(e, (Enemy_State + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

ChkUnderEnemy:
    smb_set(e, &e->a, (uint8_t)0x00); // set flag in A for save vertical coordinate
    smb_set(e, &e->y, (uint8_t)0x15); // set Y to check the bottom middle (8,18) of enemy object
    goto BlockBufferChk_Enemy; // hop to it!

ChkForNonSolids:
    smb_compare(e, e->a, 0x26); // blank metatile used for vines?
    if (e->z) goto NSFnd;
    smb_compare(e, e->a, 0xc2); // regular coin?
    if (e->z) goto NSFnd;
    smb_compare(e, e->a, 0xc3); // underwater coin?
    if (e->z) goto NSFnd;
    smb_compare(e, e->a, 0x5f); // hidden coin block?
    if (e->z) goto NSFnd;
    smb_compare(e, e->a, 0x60); // hidden 1-up block?

NSFnd:
    goto Return;

//------------------------------------------------------------------------

FireballBGCollision:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Fireball_Y_Position + e->x))); // check fireball's vertical coordinate
    smb_compare(e, e->a, 0x18);
    if ((!e->c)) goto ClearBounceFlag;
    smb_push_ret(e, 490); goto BlockBufferChk_FBall; Return_490: // do fireball to background collision detection on bottom of it
    if (e->z) goto ClearBounceFlag;
    smb_push_ret(e, 491); goto ChkForNonSolids; Return_491: // check for non-solid metatiles
    if (e->z) goto ClearBounceFlag;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Fireball_Y_Speed + e->x))); // if fireball's vertical speed set to move upwards,
    if (e->n) goto InitFireballExplode;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FireballBouncingFlag + e->x))); // if bouncing flag already set,
    if ((!e->z)) goto InitFireballExplode;
    smb_set(e, &e->a, (uint8_t)0xfd);
    smb_write(e, (Fireball_Y_Speed + e->x), e->a); // otherwise set vertical speed to move upwards (give it bounce)
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, (FireballBouncingFlag + e->x), e->a); // set bouncing flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Fireball_Y_Position + e->x)));
    smb_and(e, &e->a, (uint8_t)0xf8); // modify vertical coordinate to land it properly
    smb_write(e, (Fireball_Y_Position + e->x), e->a); // store as new vertical coordinate
    goto Return; // leave

//------------------------------------------------------------------------

ClearBounceFlag:
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (FireballBouncingFlag + e->x), e->a); // clear bouncing flag by default
    goto Return; // leave

//------------------------------------------------------------------------

InitFireballExplode:
    smb_set(e, &e->a, (uint8_t)0x80);
    smb_write(e, (Fireball_State + e->x), e->a); // set exploding flag in fireball's state
    smb_set(e, &e->a, (uint8_t)Sfx_Bump);
    smb_write(e, Square1SoundQueue, e->a); // load bump sound
    goto Return; // leave

//------------------------------------------------------------------------

GetFireballBoundBox:
    smb_set(e, &e->a, (uint8_t)e->x); // add seven bytes to offset
    e->c = (uint8_t)0; // to use in routines as offset for fireball
    smb_add(e, &e->a, (uint8_t)0x07);
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->y, (uint8_t)0x02); // set offset for relative coordinates
    if ((!e->z)) goto FBallB;

GetMiscBoundBox:
    smb_set(e, &e->a, (uint8_t)e->x); // add nine bytes to offset
    e->c = (uint8_t)0; // to use in routines as offset for misc object
    smb_add(e, &e->a, (uint8_t)0x09);
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->y, (uint8_t)0x06); // set offset for relative coordinates

FBallB: // get bounding box coordinates
    smb_push_ret(e, 492); goto BoundingBoxCore; Return_492:
    goto CheckRightScreenBBox; // jump to handle any offscreen coordinates

GetEnemyBoundBox:
    smb_set(e, &e->y, (uint8_t)0x48); // store bitmask here for now
    smb_write(e, 0x00, e->y);
    smb_set(e, &e->y, (uint8_t)0x44); // store another bitmask here for now and jump
    goto GetMaskedOffScrBits;

SmallPlatformBoundBox:
    smb_set(e, &e->y, (uint8_t)0x08); // store bitmask here for now
    smb_write(e, 0x00, e->y);
    smb_set(e, &e->y, (uint8_t)0x04); // store another bitmask here for now

GetMaskedOffScrBits:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_X_Position + e->x))); // get enemy object position relative
    e->c = (uint8_t)1; // to the left side of the screen
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_X_Pos));
    smb_write(e, 0x01, e->a); // store here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_PageLoc + e->x))); // subtract borrow from current page location
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_PageLoc)); // of left side
    if (e->n) goto CMBits;
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01));
    if (e->z) goto CMBits;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x00)); // if to the right of left edge, use value in $00 for A

CMBits: // otherwise use contents of Y
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_OffscreenBits)); // preserve bitwise whatever's in here
    smb_write(e, (EnemyOffscrBitsMasked + e->x), e->a); // save masked offscreen bits here
    if ((!e->z)) goto MoveBoundBoxOffscreen;
    goto SetupEOffsetFBBox; // otherwise, do something else

LargePlatformBoundBox:
    smb_inc(e, &e->x); // increment X to get the proper offset
    smb_push_ret(e, 493); goto GetXOffscreenBits; Return_493: // then jump directly to the sub for horizontal offscreen bits
    smb_dec(e, &e->x); // decrement to return to original offset
    smb_compare(e, e->a, 0xfe); // if completely offscreen, branch to put entire bounding
    if (e->c) goto MoveBoundBoxOffscreen;

SetupEOffsetFBBox:
    smb_set(e, &e->a, (uint8_t)e->x); // add 1 to offset to properly address
    e->c = (uint8_t)0; // the enemy object memory locations
    smb_add(e, &e->a, (uint8_t)0x01);
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->y, (uint8_t)0x01); // load 1 as offset here, same reason
    smb_push_ret(e, 494); goto BoundingBoxCore; Return_494: // do a sub to get the coordinates of the bounding box
    goto CheckRightScreenBBox; // jump to handle offscreen coordinates of bounding box

MoveBoundBoxOffscreen:
    smb_set(e, &e->a, (uint8_t)e->x); // multiply offset by 4
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_set(e, &e->y, (uint8_t)e->a); // use as offset here
    smb_set(e, &e->a, (uint8_t)0xff);
    smb_write(e, (EnemyBoundingBoxCoord + e->y), e->a); // load value into four locations here and leave
    smb_write(e, ((EnemyBoundingBoxCoord + 1) + e->y), e->a);
    smb_write(e, ((EnemyBoundingBoxCoord + 2) + e->y), e->a);
    smb_write(e, ((EnemyBoundingBoxCoord + 3) + e->y), e->a);
    goto Return;

//------------------------------------------------------------------------

BoundingBoxCore:
    smb_write(e, 0x00, e->x); // save offset here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Rel_YPos + e->y))); // store object coordinates relative to screen
    smb_write(e, 0x02, e->a); // vertically and horizontally, respectively
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Rel_XPos + e->y)));
    smb_write(e, 0x01, e->a);
    smb_set(e, &e->a, (uint8_t)e->x); // multiply offset by four and save to stack
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_pha(e);
    smb_set(e, &e->y, (uint8_t)e->a); // use as offset for Y, X is left alone
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObj_BoundBoxCtrl + e->x))); // load value here to be used as offset for X
    smb_shl(e, &e->a, 1); // multiply that by four and use as X
    smb_shl(e, &e->a, 1);
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // add the first number in the bounding box data to the
    e->c = (uint8_t)0; // relative horizontal coordinate using enemy object offset
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundBoxCtrlData + e->x))); // and store somewhere using same offset * 4
    smb_write(e, (BoundingBox_UL_Corner + e->y), e->a); // store here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((BoundBoxCtrlData + 2) + e->x))); // add the third number in the bounding box data to the
    smb_write(e, (BoundingBox_LR_Corner + e->y), e->a); // relative horizontal coordinate and store
    smb_inc(e, &e->x); // increment both offsets
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // add the second number to the relative vertical coordinate
    e->c = (uint8_t)0; // using incremented offset and store using the other
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundBoxCtrlData + e->x))); // incremented offset
    smb_write(e, (BoundingBox_UL_Corner + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((BoundBoxCtrlData + 2) + e->x))); // add the fourth number to the relative vertical coordinate
    smb_write(e, (BoundingBox_LR_Corner + e->y), e->a); // and store
    smb_pla(e); // get original offset loaded into $00 * y from stack
    smb_set(e, &e->y, (uint8_t)e->a); // use as Y
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x00)); // get original offset and use as X again
    goto Return;

//------------------------------------------------------------------------

CheckRightScreenBBox:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_X_Pos)); // add 128 pixels to left side of screen
    e->c = (uint8_t)0; // and store as horizontal coordinate of middle
    smb_add(e, &e->a, (uint8_t)0x80);
    smb_write(e, 0x02, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_PageLoc)); // add carry to page location of left side of screen
    smb_add(e, &e->a, (uint8_t)0x00); // and store as page location of middle
    smb_write(e, 0x01, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_X_Position + e->x))); // get horizontal coordinate
    smb_compare(e, e->a, smb_read(e, (uint16_t)0x02)); // compare against middle horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_PageLoc + e->x))); // get page location
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // subtract from middle page location
    if ((!e->c)) goto CheckLeftScreenBBox;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_DR_XPos + e->y))); // check right-side edge of bounding box for offscreen
    if (e->n) goto NoOfs;
    smb_set(e, &e->a, (uint8_t)0xff); // load offscreen value here to use on one or both horizontal sides
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_UL_XPos + e->y))); // check left-side edge of bounding box for offscreen
    if (e->n) goto SORte;
    smb_write(e, (BoundingBox_UL_XPos + e->y), e->a); // store offscreen value for left side

SORte: // store offscreen value for right side
    smb_write(e, (BoundingBox_DR_XPos + e->y), e->a);

NoOfs: // get object offset and leave
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

CheckLeftScreenBBox:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_UL_XPos + e->y))); // check left-side edge of bounding box for offscreen
    if ((!e->n)) goto NoOfs2;
    smb_compare(e, e->a, 0xa0); // check to see if left-side edge is in the middle of the
    if ((!e->c)) goto NoOfs2;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_DR_XPos + e->y))); // check right-side edge of bounding box for offscreen
    if ((!e->n)) goto SOLft;
    smb_write(e, (BoundingBox_DR_XPos + e->y), e->a); // store offscreen value for right side

SOLft: // store offscreen value for left side
    smb_write(e, (BoundingBox_UL_XPos + e->y), e->a);

NoOfs2: // get object offset and leave
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

PlayerCollisionCore:
    smb_set(e, &e->x, (uint8_t)0x00); // initialize X to use player's bounding box for comparison

SprObjectCollisionCore:
    smb_write(e, 0x06, e->y); // save contents of Y here
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, 0x07, e->a); // save value 1 here as counter, compare horizontal coordinates first

CollisionCoreLoop:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_UL_Corner + e->y))); // compare left/top coordinates
    smb_compare(e, e->a, smb_read(e, (uint16_t)(BoundingBox_UL_Corner + e->x))); // of first and second objects' bounding boxes
    if (e->c) goto FirstBoxGreater;
    smb_compare(e, e->a, smb_read(e, (uint16_t)(BoundingBox_LR_Corner + e->x))); // otherwise compare to right/bottom of second
    if ((!e->c)) goto SecondBoxVerticalChk;
    if (e->z) goto CollisionFound;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_LR_Corner + e->y))); // if somehow greater, check to see if bottom of
    smb_compare(e, e->a, smb_read(e, (uint16_t)(BoundingBox_UL_Corner + e->y))); // first object's bounding box is greater than its top
    if ((!e->c)) goto CollisionFound;
    smb_compare(e, e->a, smb_read(e, (uint16_t)(BoundingBox_UL_Corner + e->x))); // otherwise compare bottom of first bounding box to the top
    if (e->c) goto CollisionFound;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x06)); // otherwise return with carry clear and Y = $0006
    goto Return; // note horizontal wrapping never occurs

//------------------------------------------------------------------------

SecondBoxVerticalChk:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_LR_Corner + e->x))); // check to see if the vertical bottom of the box
    smb_compare(e, e->a, smb_read(e, (uint16_t)(BoundingBox_UL_Corner + e->x))); // is greater than the vertical top
    if ((!e->c)) goto CollisionFound;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_LR_Corner + e->y))); // otherwise compare horizontal right or vertical bottom
    smb_compare(e, e->a, smb_read(e, (uint16_t)(BoundingBox_UL_Corner + e->x))); // of first box with horizontal left or vertical top of second box
    if (e->c) goto CollisionFound;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x06)); // otherwise return with carry clear and Y = $0006
    goto Return;

//------------------------------------------------------------------------

FirstBoxGreater:
    smb_compare(e, e->a, smb_read(e, (uint16_t)(BoundingBox_UL_Corner + e->x))); // compare first and second box horizontal left/vertical top again
    if (e->z) goto CollisionFound;
    smb_compare(e, e->a, smb_read(e, (uint16_t)(BoundingBox_LR_Corner + e->x))); // if not, compare with second object right or bottom edge
    if ((!e->c)) goto CollisionFound;
    if (e->z) goto CollisionFound;
    smb_compare(e, e->a, smb_read(e, (uint16_t)(BoundingBox_LR_Corner + e->y))); // otherwise check to see if top of first box is greater than bottom
    if ((!e->c)) goto NoCollisionFound;
    if (e->z) goto NoCollisionFound;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BoundingBox_LR_Corner + e->y))); // otherwise compare bottom of first to top of second
    smb_compare(e, e->a, smb_read(e, (uint16_t)(BoundingBox_UL_Corner + e->x))); // if bottom of first is greater than top of second, vertical wrap
    if (e->c) goto CollisionFound;

NoCollisionFound:
    e->c = (uint8_t)0; // clear carry, then load value set earlier, then leave
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x06)); // like previous ones, if horizontal coordinates do not collide, we do
    goto Return; // not bother checking vertical ones, because what's the point?

//------------------------------------------------------------------------

CollisionFound:
    smb_inc(e, &e->x); // increment offsets on both objects to check
    smb_inc(e, &e->y); // the vertical coordinates
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x07, &tmp); smb_dec(e, p_tmp); } // decrement counter to reflect this
    if ((!e->n)) goto CollisionCoreLoop;
    e->c = (uint8_t)1; // otherwise we already did both sets, therefore collision, so set carry
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x06)); // load original value set here earlier, then leave
    goto Return;

//------------------------------------------------------------------------

BlockBufferChk_Enemy:
    smb_pha(e); // save contents of A to stack
    smb_set(e, &e->a, (uint8_t)e->x);
    e->c = (uint8_t)0; // add 1 to X to run sub with enemy offset in mind
    smb_add(e, &e->a, (uint8_t)0x01);
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_pla(e); // pull A from stack and jump elsewhere
    goto BBChk_E;

ResidualMiscObjectCode:
    if (0) goto ResidualMiscObjectCode;
    smb_set(e, &e->a, (uint8_t)e->x);
    e->c = (uint8_t)0; // supposedly used once to set offset for
    smb_add(e, &e->a, (uint8_t)0x0d); // miscellaneous objects
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->y, (uint8_t)0x1b); // supposedly used once to set offset for block buffer data
    goto ResJmpM; // probably used in early stages to do misc to bg collision detection

BlockBufferChk_FBall:
    smb_set(e, &e->y, (uint8_t)0x1a); // set offset for block buffer adder data
    smb_set(e, &e->a, (uint8_t)e->x);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x07); // add seven bytes to use
    smb_set(e, &e->x, (uint8_t)e->a);

ResJmpM: // set A to return vertical coordinate
    smb_set(e, &e->a, (uint8_t)0x00);

BBChk_E: // do collision detection subroutine for sprite object
    smb_push_ret(e, 495); goto BlockBufferCollision; Return_495:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get object offset
    smb_compare(e, e->a, 0x00); // check to see if object bumped into anything
    goto Return;

//------------------------------------------------------------------------

BlockBufferColli_Feet:
    smb_inc(e, &e->y); // if branched here, increment to next set of adders

BlockBufferColli_Head:
    smb_set(e, &e->a, (uint8_t)0x00); // set flag to return vertical coordinate
    goto Skip_9;

BlockBufferColli_Side:
    smb_set(e, &e->a, (uint8_t)0x01); // set flag to return horizontal coordinate
Skip_9:
    smb_set(e, &e->x, (uint8_t)0x00); // set offset for player object

BlockBufferCollision:
    smb_pha(e); // save contents of A to stack
    smb_write(e, 0x04, e->y); // save contents of Y here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BlockBuffer_X_Adder + e->y))); // add horizontal coordinate
    e->c = (uint8_t)0; // of object to value obtained using Y as offset
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_X_Position + e->x)));
    smb_write(e, 0x05, e->a); // store here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_PageLoc + e->x)));
    smb_add(e, &e->a, (uint8_t)0x00); // add carry to page location
    smb_and(e, &e->a, (uint8_t)0x01); // get LSB, mask out all other bits
    smb_shr(e, &e->a, 1); // move to carry
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x05)); // get stored value
    smb_ror(e, &e->a); // rotate carry to MSB of A
    smb_shr(e, &e->a, 1); // and effectively move high nybble to
    smb_shr(e, &e->a, 1); // lower, LSB which became MSB will be
    smb_shr(e, &e->a, 1); // d4 at this point
    smb_push_ret(e, 496); goto GetBlockBufferAddr; Return_496: // get address of block buffer into $06, $07
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x04)); // get old contents of Y
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_Position + e->x))); // get vertical coordinate of object
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BlockBuffer_Y_Adder + e->y))); // add it to value obtained using Y as offset
    smb_and(e, &e->a, (uint8_t)0b11110000); // mask out low nybble
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)0x20); // subtract 32 pixels for the status bar
    smb_write(e, 0x02, e->a); // store result here
    smb_set(e, &e->y, (uint8_t)e->a); // use as offset for block buffer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)0x06) + e->y))); // check current content of block buffer
    smb_write(e, 0x03, e->a); // and store here
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x04)); // get old contents of Y again
    smb_pla(e); // pull A from stack
    if ((!e->z)) goto RetXC;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_Position + e->x))); // if A = 0, load vertical coordinate
    goto RetYC; // and jump

RetXC: // otherwise load horizontal coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_X_Position + e->x)));

RetYC: // and mask out high nybble
    smb_and(e, &e->a, (uint8_t)0b00001111);
    smb_write(e, 0x04, e->a); // store masked out result here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x03)); // get saved content of block buffer
    goto Return; // and leave

//------------------------------------------------------------------------

DrawVine:
    smb_write(e, 0x00, e->y); // save offset here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_YPos)); // get relative vertical coordinate
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(VineYPosAdder + e->y))); // add value using offset in Y to get value
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(VineObjOffset + e->y))); // get offset to vine
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x))); // get sprite data offset
    smb_write(e, 0x02, e->y); // store sprite data offset here
    smb_push_ret(e, 497); goto SixSpriteStacker; Return_497: // stack six sprites on top of each other vertically
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos)); // get relative horizontal coordinate
    smb_write(e, (Sprite_X_Position + e->y), e->a); // store in first, third and fifth sprites
    smb_write(e, ((Sprite_X_Position + 8) + e->y), e->a);
    smb_write(e, ((Sprite_X_Position + 16) + e->y), e->a);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x06); // add six pixels to second, fourth and sixth sprites
    smb_write(e, ((Sprite_X_Position + 4) + e->y), e->a); // to give characteristic staggered vine shape to
    smb_write(e, ((Sprite_X_Position + 12) + e->y), e->a); // our vertical stack of sprites
    smb_write(e, ((Sprite_X_Position + 20) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)0b00100001); // set bg priority and palette attribute bits
    smb_write(e, (Sprite_Attributes + e->y), e->a); // set in first, third and fifth sprites
    smb_write(e, ((Sprite_Attributes + 8) + e->y), e->a);
    smb_write(e, ((Sprite_Attributes + 16) + e->y), e->a);
    smb_or(e, &e->a, (uint8_t)0b01000000); // additionally, set horizontal flip bit
    smb_write(e, ((Sprite_Attributes + 4) + e->y), e->a); // for second, fourth and sixth sprites
    smb_write(e, ((Sprite_Attributes + 12) + e->y), e->a);
    smb_write(e, ((Sprite_Attributes + 20) + e->y), e->a);
    smb_set(e, &e->x, (uint8_t)0x05); // set tiles for six sprites

VineTL: // set tile number for sprite
    smb_set(e, &e->a, (uint8_t)0xe1);
    smb_write(e, (Sprite_Tilenumber + e->y), e->a);
    smb_inc(e, &e->y); // move offset to next sprite data
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_dec(e, &e->x); // move onto next sprite
    if ((!e->n)) goto VineTL;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x02)); // get original offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // get offset to vine adding data
    if ((!e->z)) goto SkpVTop;
    smb_set(e, &e->a, (uint8_t)0xe0);
    smb_write(e, (Sprite_Tilenumber + e->y), e->a); // set other tile number for top of vine

SkpVTop: // start with the first sprite again
    smb_set(e, &e->x, (uint8_t)0x00);

ChkFTop: // get original starting vertical coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VineStart_Y_Position));
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Sprite_Y_Position + e->y))); // subtract top-most sprite's Y coordinate
    smb_compare(e, e->a, 0x64); // if two coordinates are less than 100/$64 pixels
    if ((!e->c)) goto NextVSp;
    smb_set(e, &e->a, (uint8_t)0xf8);
    smb_write(e, (Sprite_Y_Position + e->y), e->a); // otherwise move sprite offscreen

NextVSp: // move offset to next OAM data
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_inc(e, &e->x); // move onto next sprite
    smb_compare(e, e->x, 0x06); // do this until all sprites are checked
    if ((!e->z)) goto ChkFTop;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x00)); // return offset set earlier
    goto Return;

//------------------------------------------------------------------------

SixSpriteStacker:
    smb_set(e, &e->x, (uint8_t)0x06); // do six sprites

StkLp: // store X or Y coordinate into OAM data
    smb_write(e, (Sprite_Data + e->y), e->a);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // add eight pixels
    smb_inc(e, &e->y);
    smb_inc(e, &e->y); // move offset four bytes forward
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);
    smb_dec(e, &e->x); // do another sprite
    if ((!e->z)) goto StkLp;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0x02)); // get saved OAM data offset and leave
    goto Return;

//------------------------------------------------------------------------

DrawHammer:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Misc_SprDataOffset + e->x))); // get misc object OAM data offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl));
    if ((!e->z)) goto ForceHPose;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_State + e->x))); // otherwise get hammer's state
    smb_and(e, &e->a, (uint8_t)0b01111111); // mask out d7
    smb_compare(e, e->a, 0x01); // check to see if set to 1 yet
    if (e->z) goto GetHPose;

ForceHPose: // reset offset here
    smb_set(e, &e->x, (uint8_t)0x00);
    if (e->z) goto RenderH;

GetHPose: // get frame counter
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_shr(e, &e->a, 1); // move d3-d2 to d1-d0
    smb_shr(e, &e->a, 1);
    smb_and(e, &e->a, (uint8_t)0b00000011); // mask out all but d1-d0 (changes every four frames)
    smb_set(e, &e->x, (uint8_t)e->a); // use as timing offset

RenderH: // get relative vertical coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Misc_Rel_YPos));
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirstSprYPos + e->x))); // add first sprite vertical adder based on offset
    smb_write(e, (Sprite_Y_Position + e->y), e->a); // store as sprite Y coordinate for first sprite
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SecondSprYPos + e->x))); // add second sprite vertical adder based on offset
    smb_write(e, ((Sprite_Y_Position + 4) + e->y), e->a); // store as sprite Y coordinate for second sprite
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Misc_Rel_XPos)); // get relative horizontal coordinate
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirstSprXPos + e->x))); // add first sprite horizontal adder based on offset
    smb_write(e, (Sprite_X_Position + e->y), e->a); // store as sprite X coordinate for first sprite
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SecondSprXPos + e->x))); // add second sprite horizontal adder based on offset
    smb_write(e, ((Sprite_X_Position + 4) + e->y), e->a); // store as sprite X coordinate for second sprite
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FirstSprTilenum + e->x)));
    smb_write(e, (Sprite_Tilenumber + e->y), e->a); // get and store tile number of first sprite
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SecondSprTilenum + e->x)));
    smb_write(e, ((Sprite_Tilenumber + 4) + e->y), e->a); // get and store tile number of second sprite
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(HammerSprAttrib + e->x)));
    smb_write(e, (Sprite_Attributes + e->y), e->a); // get and store attribute bytes for both
    smb_write(e, ((Sprite_Attributes + 4) + e->y), e->a); // note in this case they use the same data
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get misc object offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Misc_OffscreenBits));
    smb_and(e, &e->a, (uint8_t)0b11111100); // check offscreen bits
    if (e->z) goto NoHOffscr;
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, (Misc_State + e->x), e->a); // otherwise nullify misc object state
    smb_set(e, &e->a, (uint8_t)0xf8);
    smb_push_ret(e, 498); goto DumpTwoSpr; Return_498: // do sub to move hammer sprites offscreen

NoHOffscr: // leave
    goto Return;

//------------------------------------------------------------------------

FlagpoleGfxHandler:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x))); // get sprite data offset for flagpole flag
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos)); // get relative horizontal coordinate
    smb_write(e, (Sprite_X_Position + e->y), e->a); // store as X coordinate for first sprite
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // add eight pixels and store
    smb_write(e, ((Sprite_X_Position + 4) + e->y), e->a); // as X coordinate for second and third sprites
    smb_write(e, ((Sprite_X_Position + 8) + e->y), e->a);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x0c); // add twelve more pixels and
    smb_write(e, 0x05, e->a); // store here to be used later by floatey number
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get vertical coordinate
    smb_push_ret(e, 499); goto DumpTwoSpr; Return_499: // and do sub to dump into first and second sprites
    smb_add(e, &e->a, (uint8_t)0x08); // add eight pixels
    smb_write(e, ((Sprite_Y_Position + 8) + e->y), e->a); // and store into third sprite
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FlagpoleFNum_Y_Pos)); // get vertical coordinate for floatey number
    smb_write(e, 0x02, e->a); // store it here
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, 0x03, e->a); // set value for flip which will not be used, and
    smb_write(e, 0x04, e->a); // attribute byte for floatey number
    smb_write(e, (Sprite_Attributes + e->y), e->a); // set attribute bytes for all three sprites
    smb_write(e, ((Sprite_Attributes + 4) + e->y), e->a);
    smb_write(e, ((Sprite_Attributes + 8) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)0x7e);
    smb_write(e, (Sprite_Tilenumber + e->y), e->a); // put triangle shaped tile
    smb_write(e, ((Sprite_Tilenumber + 8) + e->y), e->a); // into first and third sprites
    smb_set(e, &e->a, (uint8_t)0x7f);
    smb_write(e, ((Sprite_Tilenumber + 4) + e->y), e->a); // put skull tile into second sprite
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FlagpoleCollisionYPos)); // get vertical coordinate at time of collision
    if (e->z) goto ChkFlagOffscreen;
    smb_set(e, &e->a, (uint8_t)e->y);
    e->c = (uint8_t)0; // add 12 bytes to sprite data offset
    smb_add(e, &e->a, (uint8_t)0x0c);
    smb_set(e, &e->y, (uint8_t)e->a); // put back in Y
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FlagpoleScore)); // get offset used to award points for touching flagpole
    smb_shl(e, &e->a, 1); // multiply by 2 to get proper offset here
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FlagpoleScoreNumTiles + e->x))); // get appropriate tile data
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((FlagpoleScoreNumTiles + 1) + e->x)));
    smb_push_ret(e, 500); goto DrawOneSpriteRow; Return_500: // use it to render floatey number

ChkFlagOffscreen:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get object offset for flag
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x))); // get OAM data offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_OffscreenBits)); // get offscreen bits
    smb_and(e, &e->a, (uint8_t)0b00001110); // mask out all but d3-d1
    if (e->z) goto ExitDumpSpr;

MoveSixSpritesOffscreen:
    smb_set(e, &e->a, (uint8_t)0xf8); // set offscreen coordinate if jumping here

DumpSixSpr:
    smb_write(e, ((Sprite_Data + 20) + e->y), e->a); // dump A contents
    smb_write(e, ((Sprite_Data + 16) + e->y), e->a); // into third row sprites

DumpFourSpr:
    smb_write(e, ((Sprite_Data + 12) + e->y), e->a); // into second row sprites

DumpThreeSpr:
    smb_write(e, ((Sprite_Data + 8) + e->y), e->a);

DumpTwoSpr:
    smb_write(e, ((Sprite_Data + 4) + e->y), e->a); // and into first row sprites
    smb_write(e, (Sprite_Data + e->y), e->a);

ExitDumpSpr:
    goto Return;

//------------------------------------------------------------------------

DrawLargePlatform:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x))); // get OAM data offset
    smb_write(e, 0x02, e->y); // store here
    smb_inc(e, &e->y); // add 3 to it for offset
    smb_inc(e, &e->y); // to X coordinate
    smb_inc(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos)); // get horizontal relative coordinate
    smb_push_ret(e, 501); goto SixSpriteStacker; Return_501: // store X coordinates using A as base, stack horizontally
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get vertical coordinate
    smb_push_ret(e, 502); goto DumpFourSpr; Return_502: // dump into first four sprites as Y coordinate
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)AreaType));
    smb_compare(e, e->y, 0x03); // check for castle-type level
    if (e->z) goto ShrinkPlatform;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SecondaryHardMode)); // check for secondary hard mode flag set
    if (e->z) goto SetLast2Platform;

ShrinkPlatform:
    smb_set(e, &e->a, (uint8_t)0xf8); // load offscreen coordinate if flag set or castle-type level

SetLast2Platform:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x))); // get OAM data offset
    smb_write(e, ((Sprite_Y_Position + 16) + e->y), e->a); // store vertical coordinate or offscreen
    smb_write(e, ((Sprite_Y_Position + 20) + e->y), e->a); // coordinate into last two sprites as Y coordinate
    smb_set(e, &e->a, (uint8_t)0x5b); // load default tile for platform (girder)
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)CloudTypeOverride));
    if (e->z) goto SetPlatformTilenum;
    smb_set(e, &e->a, (uint8_t)0x75); // otherwise load other tile for platform (puff)

SetPlatformTilenum:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object buffer offset
    smb_inc(e, &e->y); // increment Y for tile offset
    smb_push_ret(e, 503); goto DumpSixSpr; Return_503: // dump tile number into all six sprites
    smb_set(e, &e->a, (uint8_t)0x02); // set palette controls
    smb_inc(e, &e->y); // increment Y for sprite attributes
    smb_push_ret(e, 504); goto DumpSixSpr; Return_504: // dump attributes into all six sprites
    smb_inc(e, &e->x); // increment X for enemy objects
    smb_push_ret(e, 505); goto GetXOffscreenBits; Return_505: // get offscreen bits again
    smb_dec(e, &e->x);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x))); // get OAM data offset
    smb_shl(e, &e->a, 1); // rotate d7 into carry, save remaining
    smb_pha(e); // bits to the stack
    if ((!e->c)) goto SChk2;
    smb_set(e, &e->a, (uint8_t)0xf8); // if d7 was set, move first sprite offscreen
    smb_write(e, (Sprite_Y_Position + e->y), e->a);

SChk2: // get bits from stack
    smb_pla(e);
    smb_shl(e, &e->a, 1); // rotate d6 into carry
    smb_pha(e); // save to stack
    if ((!e->c)) goto SChk3;
    smb_set(e, &e->a, (uint8_t)0xf8); // if d6 was set, move second sprite offscreen
    smb_write(e, ((Sprite_Y_Position + 4) + e->y), e->a);

SChk3: // get bits from stack
    smb_pla(e);
    smb_shl(e, &e->a, 1); // rotate d5 into carry
    smb_pha(e); // save to stack
    if ((!e->c)) goto SChk4;
    smb_set(e, &e->a, (uint8_t)0xf8); // if d5 was set, move third sprite offscreen
    smb_write(e, ((Sprite_Y_Position + 8) + e->y), e->a);

SChk4: // get bits from stack
    smb_pla(e);
    smb_shl(e, &e->a, 1); // rotate d4 into carry
    smb_pha(e); // save to stack
    if ((!e->c)) goto SChk5;
    smb_set(e, &e->a, (uint8_t)0xf8); // if d4 was set, move fourth sprite offscreen
    smb_write(e, ((Sprite_Y_Position + 12) + e->y), e->a);

SChk5: // get bits from stack
    smb_pla(e);
    smb_shl(e, &e->a, 1); // rotate d3 into carry
    smb_pha(e); // save to stack
    if ((!e->c)) goto SChk6;
    smb_set(e, &e->a, (uint8_t)0xf8); // if d3 was set, move fifth sprite offscreen
    smb_write(e, ((Sprite_Y_Position + 16) + e->y), e->a);

SChk6: // get bits from stack
    smb_pla(e);
    smb_shl(e, &e->a, 1); // rotate d2 into carry
    if ((!e->c)) goto SLChk;
    smb_set(e, &e->a, (uint8_t)0xf8);
    smb_write(e, ((Sprite_Y_Position + 20) + e->y), e->a); // if d2 was set, move sixth sprite offscreen

SLChk: // check d7 of offscreen bits
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_OffscreenBits));
    smb_shl(e, &e->a, 1); // and if d7 is not set, skip sub
    if ((!e->c)) goto ExDLPl;
    smb_push_ret(e, 506); goto MoveSixSpritesOffscreen; Return_506: // otherwise branch to move all sprites offscreen

ExDLPl:
    goto Return;

//------------------------------------------------------------------------

DrawFloateyNumber_Coin:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_shr(e, &e->a, 1); // divide by 2
    if (e->c) goto NotRsNum;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Misc_Y_Position + e->x), &tmp); smb_dec(e, p_tmp); } // otherwise, decrement vertical coordinate

NotRsNum: // get vertical coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_Y_Position + e->x)));
    smb_push_ret(e, 507); goto DumpTwoSpr; Return_507: // dump into both sprites
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Misc_Rel_XPos)); // get relative horizontal coordinate
    smb_write(e, (Sprite_X_Position + e->y), e->a); // store as X coordinate for first sprite
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // add eight pixels
    smb_write(e, ((Sprite_X_Position + 4) + e->y), e->a); // store as X coordinate for second sprite
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, (Sprite_Attributes + e->y), e->a); // store attribute byte in both sprites
    smb_write(e, ((Sprite_Attributes + 4) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)0xf7);
    smb_write(e, (Sprite_Tilenumber + e->y), e->a); // put tile numbers into both sprites
    smb_set(e, &e->a, (uint8_t)0xfb); // that resemble "200"
    smb_write(e, ((Sprite_Tilenumber + 4) + e->y), e->a);
    goto ExJCGfx; // then jump to leave (why not an rts here instead?)

JCoinGfxHandler:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Misc_SprDataOffset + e->x))); // get coin/floatey number's OAM data offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_State + e->x))); // get state of misc object
    smb_compare(e, e->a, 0x02); // if 2 or greater,
    if (e->c) goto DrawFloateyNumber_Coin;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Misc_Y_Position + e->x))); // store vertical coordinate as
    smb_write(e, (Sprite_Y_Position + e->y), e->a); // Y coordinate for first sprite
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // add eight pixels
    smb_write(e, ((Sprite_Y_Position + 4) + e->y), e->a); // store as Y coordinate for second sprite
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Misc_Rel_XPos)); // get relative horizontal coordinate
    smb_write(e, (Sprite_X_Position + e->y), e->a);
    smb_write(e, ((Sprite_X_Position + 4) + e->y), e->a); // store as X coordinate for first and second sprites
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_shr(e, &e->a, 1); // divide by 2 to alter every other frame
    smb_and(e, &e->a, (uint8_t)0b00000011); // mask out d2-d1
    smb_set(e, &e->x, (uint8_t)e->a); // use as graphical offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(JumpingCoinTiles + e->x))); // load tile number
    smb_inc(e, &e->y); // increment OAM data offset to write tile numbers
    smb_push_ret(e, 508); goto DumpTwoSpr; Return_508: // do sub to dump tile number into both sprites
    smb_dec(e, &e->y); // decrement to get old offset
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, (Sprite_Attributes + e->y), e->a); // set attribute byte in first sprite
    smb_set(e, &e->a, (uint8_t)0x82);
    smb_write(e, ((Sprite_Attributes + 4) + e->y), e->a); // set attribute byte with vertical flip in second sprite
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get misc object offset

ExJCGfx: // leave
    goto Return;

//------------------------------------------------------------------------

DrawPowerUp:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + 5))); // get power-up's sprite data offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_YPos)); // get relative vertical coordinate
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // add eight pixels
    smb_write(e, 0x02, e->a); // store result here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos)); // get relative horizontal coordinate
    smb_write(e, 0x05, e->a); // store here
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)PowerUpType)); // get power-up type
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PowerUpAttributes + e->x))); // get attribute data for power-up type
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprAttrib + 5))); // add background priority bit if set
    smb_write(e, 0x04, e->a); // store attributes here
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_pha(e); // save power-up type to the stack
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1); // multiply by four to get proper offset
    smb_set(e, &e->x, (uint8_t)e->a); // use as X
    smb_set(e, &e->a, (uint8_t)0x01);
    smb_write(e, 0x07, e->a); // set counter here to draw two rows of sprite object
    smb_write(e, 0x03, e->a); // init d1 of flip control

PUpDrawLoop:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PowerUpGfxTable + e->x))); // load left tile of power-up object
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PowerUpGfxTable + 1) + e->x))); // load right tile
    smb_push_ret(e, 509); goto DrawOneSpriteRow; Return_509: // branch to draw one row of our power-up object
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x07, &tmp); smb_dec(e, p_tmp); } // decrement counter
    if ((!e->n)) goto PUpDrawLoop;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + 5))); // get sprite data offset again
    smb_pla(e); // pull saved power-up type from the stack
    if (e->z) goto PUpOfs;
    smb_compare(e, e->a, 0x03);
    if (e->z) goto PUpOfs;
    smb_write(e, 0x00, e->a); // store power-up type here now
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_shr(e, &e->a, 1); // divide by 2 to change colors every two frames
    smb_and(e, &e->a, (uint8_t)0b00000011); // mask out all but d1 and d0 (previously d2 and d1)
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprAttrib + 5))); // add background priority bit if any set
    smb_write(e, (Sprite_Attributes + e->y), e->a); // set as new palette bits for top left and
    smb_write(e, ((Sprite_Attributes + 4) + e->y), e->a); // top right sprites for fire flower and star
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x00));
    smb_dec(e, &e->x); // check power-up type for fire flower
    if (e->z) goto FlipPUpRightSide;
    smb_write(e, ((Sprite_Attributes + 8) + e->y), e->a); // otherwise set new palette bits  for bottom left
    smb_write(e, ((Sprite_Attributes + 12) + e->y), e->a); // and bottom right sprites as well for star only

FlipPUpRightSide:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Attributes + 4) + e->y)));
    smb_or(e, &e->a, (uint8_t)0b01000000); // set horizontal flip bit for top right sprite
    smb_write(e, ((Sprite_Attributes + 4) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Attributes + 12) + e->y)));
    smb_or(e, &e->a, (uint8_t)0b01000000); // set horizontal flip bit for bottom right sprite
    smb_write(e, ((Sprite_Attributes + 12) + e->y), e->a); // note these are only done for fire flower and star power-ups

PUpOfs: // jump to check to see if power-up is offscreen at all, then leave
    goto SprObjectOffscrChk;

EnemyGfxHandler:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get enemy object vertical position
    smb_write(e, 0x02, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos)); // get enemy object horizontal position
    smb_write(e, 0x05, e->a); // relative to screen
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x)));
    smb_write(e, 0xeb, e->y); // get sprite data offset
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, VerticalFlipFlag, e->a); // initialize vertical flip flag by default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_MovingDir + e->x)));
    smb_write(e, 0x03, e->a); // get enemy object moving direction
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprAttrib + e->x)));
    smb_write(e, 0x04, e->a); // get enemy object sprite attributes
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, PiranhaPlant); // is enemy object piranha plant?
    if ((!e->z)) goto CheckForRetainerObj;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(PiranhaPlant_Y_Speed + e->x)));
    if (e->n) goto CheckForRetainerObj;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(EnemyFrameTimer + e->x)));
    if (e->z) goto CheckForRetainerObj;
    goto Return; // if all conditions fail, leave

//------------------------------------------------------------------------

CheckForRetainerObj:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x))); // store enemy state
    smb_write(e, 0xed, e->a);
    smb_and(e, &e->a, (uint8_t)0b00011111); // nullify all but 5 LSB and use as Y
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x))); // check for mushroom retainer/princess object
    smb_compare(e, e->a, RetainerObject);
    if ((!e->z)) goto CheckForBulletBillCV;
    smb_set(e, &e->y, (uint8_t)0x00); // if found, nullify saved state in Y
    smb_set(e, &e->a, (uint8_t)0x01); // set value that will not be used
    smb_write(e, 0x03, e->a);
    smb_set(e, &e->a, (uint8_t)0x15); // set value $15 as code for mushroom retainer/princess object

CheckForBulletBillCV:
    smb_compare(e, e->a, BulletBill_CannonVar); // otherwise check for bullet bill object
    if ((!e->z)) goto CheckForJumpspring;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x02, &tmp); smb_dec(e, p_tmp); } // decrement saved vertical position
    smb_set(e, &e->a, (uint8_t)0x03);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(EnemyFrameTimer + e->x))); // get timer for enemy object
    if (e->z) goto SBBAt;
    smb_or(e, &e->a, (uint8_t)0b00100000); // otherwise do so

SBBAt: // set new sprite attributes
    smb_write(e, 0x04, e->a);
    smb_set(e, &e->y, (uint8_t)0x00); // nullify saved enemy state both in Y and in
    smb_write(e, 0xed, e->y); // memory location here
    smb_set(e, &e->a, (uint8_t)0x08); // set specific value to unconditionally branch once

CheckForJumpspring:
    smb_compare(e, e->a, JumpspringObject); // check for jumpspring object
    if ((!e->z)) goto CheckForPodoboo;
    smb_set(e, &e->y, (uint8_t)0x03); // set enemy state -2 MSB here for jumpspring object
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)JumpspringAnimCtrl)); // get current frame number for jumpspring object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(JumpspringFrameOffsets + e->x))); // load data using frame number as offset

CheckForPodoboo:
    smb_write(e, 0xef, e->a); // store saved enemy object value here
    smb_write(e, 0xec, e->y); // and Y here (enemy state -2 MSB if not changed)
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object offset
    smb_compare(e, e->a, 0x0c); // check for podoboo object
    if ((!e->z)) goto CheckBowserGfxFlag;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Speed + e->x))); // if moving upwards, branch
    if (e->n) goto CheckBowserGfxFlag;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)VerticalFlipFlag, &tmp); smb_inc(e, p_tmp); } // otherwise, set flag for vertical flip

CheckBowserGfxFlag:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserGfxFlag)); // if not drawing bowser at all, skip to something else
    if (e->z) goto CheckForGoomba;
    smb_set(e, &e->y, (uint8_t)0x16); // if set to 1, draw bowser's front
    smb_compare(e, e->a, 0x01);
    if (e->z) goto SBwsrGfxOfs;
    smb_inc(e, &e->y); // otherwise draw bowser's rear

SBwsrGfxOfs:
    smb_write(e, 0xef, e->y);

CheckForGoomba:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0xef)); // check value for goomba object
    smb_compare(e, e->y, Goomba);
    if ((!e->z)) goto CheckBowserFront;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_State + e->x)));
    smb_compare(e, e->a, 0x02); // check for defeated state
    if ((!e->c)) goto GmbaAnim;
    smb_set(e, &e->x, (uint8_t)0x04); // if defeated, write new value here
    smb_write(e, 0xec, e->x);

GmbaAnim: // check for d5 set in enemy object state
    smb_and(e, &e->a, (uint8_t)0b00100000);
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl)); // or timer disable flag set
    if ((!e->z)) goto CheckBowserFront;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b00001000); // check for every eighth frame
    if ((!e->z)) goto CheckBowserFront;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x03));
    smb_xor(e, &e->a, (uint8_t)0b00000011); // invert bits to flip horizontally every eight frames
    smb_write(e, 0x03, e->a); // leave alone otherwise

CheckBowserFront:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyAttributeData + e->y))); // load sprite attribute using enemy object
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x04)); // as offset, and add to bits already loaded
    smb_write(e, 0x04, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyGfxTableOffsets + e->y))); // load value based on enemy object as offset
    smb_set(e, &e->x, (uint8_t)e->a); // save as X
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0xec)); // get previously saved value
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserGfxFlag));
    if (e->z) goto CheckForSpiny;
    smb_compare(e, e->a, 0x01);
    if ((!e->z)) goto CheckBowserRear;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserBodyControls)); // check bowser's body control bits
    if ((!e->n)) goto ChkFrontSte;
    smb_set(e, &e->x, (uint8_t)0xde); // otherwise load offset for second frame

ChkFrontSte: // check saved enemy state
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xed));
    smb_and(e, &e->a, (uint8_t)0b00100000); // if bowser not defeated, do not set flag
    if (e->z) goto DrawBowser;

FlipBowserOver:
    smb_write(e, VerticalFlipFlag, e->x); // set vertical flip flag to nonzero

DrawBowser:
    goto DrawEnemyObject; // draw bowser's graphics now

CheckBowserRear:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserBodyControls)); // check bowser's body control bits
    smb_and(e, &e->a, (uint8_t)0x01);
    if (e->z) goto ChkRearSte;
    smb_set(e, &e->x, (uint8_t)0xe4); // otherwise load offset for second frame

ChkRearSte: // check saved enemy state
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xed));
    smb_and(e, &e->a, (uint8_t)0b00100000); // if bowser not defeated, do not set flag
    if (e->z) goto DrawBowser;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // subtract 16 pixels from
    e->c = (uint8_t)1; // saved vertical coordinate
    smb_sub(e, &e->a, (uint8_t)0x10);
    smb_write(e, 0x02, e->a);
    goto FlipBowserOver; // jump to set vertical flip flag

CheckForSpiny:
    smb_compare(e, e->x, 0x24); // check if value loaded is for spiny
    if ((!e->z)) goto CheckForLakitu;
    smb_compare(e, e->y, 0x05); // if enemy state set to $05, do this,
    if ((!e->z)) goto NotEgg;
    smb_set(e, &e->x, (uint8_t)0x30); // set to spiny egg offset
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, 0x03, e->a); // set enemy direction to reverse sprites horizontally
    smb_set(e, &e->a, (uint8_t)0x05);
    smb_write(e, 0xec, e->a); // set enemy state

NotEgg: // skip a big chunk of this if we found spiny but not in egg
    goto CheckForHammerBro;

CheckForLakitu:
    smb_compare(e, e->x, 0x90); // check value for lakitu's offset loaded
    if ((!e->z)) goto CheckUpsideDownShell;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xed));
    smb_and(e, &e->a, (uint8_t)0b00100000); // check for d5 set in enemy state
    if ((!e->z)) goto NoLAFr;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrenzyEnemyTimer));
    smb_compare(e, e->a, 0x10); // check timer to see if we've reached a certain range
    if (e->c) goto NoLAFr;
    smb_set(e, &e->x, (uint8_t)0x96); // if d6 not set and timer in range, load alt frame for lakitu

NoLAFr: // skip this next part if we found lakitu but alt frame not needed
    goto CheckDefeatedState;

CheckUpsideDownShell:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xef)); // check for enemy object => $04
    smb_compare(e, e->a, 0x04);
    if (e->c) goto CheckRightSideUpShell;
    smb_compare(e, e->y, 0x02);
    if ((!e->c)) goto CheckRightSideUpShell;
    smb_set(e, &e->x, (uint8_t)0x5a); // set for upside-down koopa shell by default
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0xef));
    smb_compare(e, e->y, BuzzyBeetle); // check for buzzy beetle object
    if ((!e->z)) goto CheckRightSideUpShell;
    smb_set(e, &e->x, (uint8_t)0x7e); // set for upside-down buzzy beetle shell if found
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x02, &tmp); smb_inc(e, p_tmp); } // increment vertical position by one pixel

CheckRightSideUpShell:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xec)); // check for value set here
    smb_compare(e, e->a, 0x04); // if enemy state < $02, do not change to shell, if
    if ((!e->z)) goto CheckForHammerBro;
    smb_set(e, &e->x, (uint8_t)0x72); // set right-side up buzzy beetle shell by default
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x02, &tmp); smb_inc(e, p_tmp); } // increment saved vertical position by one pixel
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0xef));
    smb_compare(e, e->y, BuzzyBeetle); // check for buzzy beetle object
    if (e->z) goto CheckForDefdGoomba;
    smb_set(e, &e->x, (uint8_t)0x66); // change to right-side up koopa shell if not found
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x02, &tmp); smb_inc(e, p_tmp); } // and increment saved vertical position again

CheckForDefdGoomba:
    smb_compare(e, e->y, Goomba); // check for goomba object (necessary if previously
    if ((!e->z)) goto CheckForHammerBro;
    smb_set(e, &e->x, (uint8_t)0x54); // load for regular goomba
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xed)); // note that this only gets performed if enemy state => $02
    smb_and(e, &e->a, (uint8_t)0b00100000); // check saved enemy state for d5 set
    if ((!e->z)) goto CheckForHammerBro;
    smb_set(e, &e->x, (uint8_t)0x8a); // load offset for defeated goomba
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x02, &tmp); smb_dec(e, p_tmp); } // set different value and decrement saved vertical position

CheckForHammerBro:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xef)); // check for hammer bro object
    smb_compare(e, e->a, HammerBro);
    if ((!e->z)) goto CheckForBloober;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xed));
    if (e->z) goto CheckToAnimateEnemy;
    smb_and(e, &e->a, (uint8_t)0b00001000);
    if (e->z) goto CheckDefeatedState;
    smb_set(e, &e->x, (uint8_t)0xb4); // otherwise load offset for different frame
    if ((!e->z)) goto CheckToAnimateEnemy;

CheckForBloober:
    smb_compare(e, e->x, 0x48); // check for cheep-cheep offset loaded
    if (e->z) goto CheckToAnimateEnemy;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyIntervalTimer + e->y)));
    smb_compare(e, e->a, 0x05);
    if (e->c) goto CheckDefeatedState;
    smb_compare(e, e->x, 0x3c); // check for bloober offset loaded
    if ((!e->z)) goto CheckToAnimateEnemy;
    smb_compare(e, e->a, 0x01);
    if (e->z) goto CheckDefeatedState;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x02, &tmp); smb_inc(e, p_tmp); } // increment saved vertical coordinate three pixels
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x02, &tmp); smb_inc(e, p_tmp); }
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x02, &tmp); smb_inc(e, p_tmp); }
    goto CheckAnimationStop; // and do something else

CheckToAnimateEnemy:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xef)); // check for specific enemy objects
    smb_compare(e, e->a, Goomba);
    if (e->z) goto CheckDefeatedState;
    smb_compare(e, e->a, 0x08);
    if (e->z) goto CheckDefeatedState;
    smb_compare(e, e->a, Podoboo);
    if (e->z) goto CheckDefeatedState;
    smb_compare(e, e->a, 0x18); // branch if => $18
    if (e->c) goto CheckDefeatedState;
    smb_set(e, &e->y, (uint8_t)0x00);
    smb_compare(e, e->a, 0x15); // check for mushroom retainer/princess object
    if ((!e->z)) goto CheckForSecondFrame;
    smb_inc(e, &e->y); // residual instruction
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)WorldNumber)); // are we on world 8?
    smb_compare(e, e->a, World8);
    if (e->c) goto CheckDefeatedState;
    smb_set(e, &e->x, (uint8_t)0xa2); // otherwise, set for mushroom retainer object instead
    smb_set(e, &e->a, (uint8_t)0x03); // set alternate state here
    smb_write(e, 0xec, e->a);
    if ((!e->z)) goto CheckDefeatedState;

CheckForSecondFrame:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // load frame counter
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyAnimTimingBMask + e->y))); // mask it (partly residual, one byte not ever used)
    if ((!e->z)) goto CheckDefeatedState;

CheckAnimationStop:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xed)); // check saved enemy state
    smb_and(e, &e->a, (uint8_t)0b10100000); // for d7 or d5, or check for timers stopped
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)TimerControl));
    if ((!e->z)) goto CheckDefeatedState;
    smb_set(e, &e->a, (uint8_t)e->x);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x06); // add $06 to current enemy offset
    smb_set(e, &e->x, (uint8_t)e->a); // to animate various enemy objects

CheckDefeatedState:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xed)); // check saved enemy state
    smb_and(e, &e->a, (uint8_t)0b00100000); // for d5 set
    if (e->z) goto DrawEnemyObject;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xef));
    smb_compare(e, e->a, 0x04); // check for saved enemy object => $04
    if ((!e->c)) goto DrawEnemyObject;
    smb_set(e, &e->y, (uint8_t)0x01);
    smb_write(e, VerticalFlipFlag, e->y); // set vertical flip flag
    smb_dec(e, &e->y);
    smb_write(e, 0xec, e->y); // init saved value here

DrawEnemyObject:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)0xeb)); // load sprite data offset
    smb_push_ret(e, 510); goto DrawEnemyObjRow; Return_510: // draw six tiles of data
    smb_push_ret(e, 511); goto DrawEnemyObjRow; Return_511: // into sprite data
    smb_push_ret(e, 512); goto DrawEnemyObjRow; Return_512:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy object offset
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x))); // get sprite data offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xef));
    smb_compare(e, e->a, 0x08); // get saved enemy object and check
    if ((!e->z)) goto CheckForVerticalFlip;

SkipToOffScrChk:
    goto SprObjectOffscrChk; // jump if found

CheckForVerticalFlip:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VerticalFlipFlag)); // check if vertical flip flag is set here
    if (e->z) goto CheckForESymmetry;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Sprite_Attributes + e->y))); // get attributes of first sprite we dealt with
    smb_or(e, &e->a, (uint8_t)0b10000000); // set bit for vertical flip
    smb_inc(e, &e->y);
    smb_inc(e, &e->y); // increment two bytes so that we store the vertical flip
    smb_push_ret(e, 513); goto DumpSixSpr; Return_513: // in attribute bytes of enemy obj sprite data
    smb_dec(e, &e->y);
    smb_dec(e, &e->y); // now go back to the Y coordinate offset
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_set(e, &e->x, (uint8_t)e->a); // give offset to X
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xef));
    smb_compare(e, e->a, HammerBro); // check saved enemy object for hammer bro
    if (e->z) goto FlipEnemyVertically;
    smb_compare(e, e->a, Lakitu); // check saved enemy object for lakitu
    if (e->z) goto FlipEnemyVertically;
    smb_compare(e, e->a, 0x15);
    if (e->c) goto FlipEnemyVertically;
    smb_set(e, &e->a, (uint8_t)e->x);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // if not selected objects or => $15, set
    smb_set(e, &e->x, (uint8_t)e->a); // offset in X for next row

FlipEnemyVertically:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Sprite_Tilenumber + e->x))); // load first or second row tiles
    smb_pha(e); // and save tiles to the stack
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Tilenumber + 4) + e->x)));
    smb_pha(e);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Tilenumber + 16) + e->y))); // exchange third row tiles
    smb_write(e, (Sprite_Tilenumber + e->x), e->a); // with first or second row tiles
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Tilenumber + 20) + e->y)));
    smb_write(e, ((Sprite_Tilenumber + 4) + e->x), e->a);
    smb_pla(e); // pull first or second row tiles from stack
    smb_write(e, ((Sprite_Tilenumber + 20) + e->y), e->a); // and save in third row
    smb_pla(e);
    smb_write(e, ((Sprite_Tilenumber + 16) + e->y), e->a);

CheckForESymmetry:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserGfxFlag)); // are we drawing bowser at all?
    if ((!e->z)) goto SkipToOffScrChk;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xef));
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0xec)); // get alternate enemy state
    smb_compare(e, e->a, 0x05); // check for hammer bro object
    if ((!e->z)) goto ContES;
    goto SprObjectOffscrChk; // jump if found

ContES: // check for bloober object
    smb_compare(e, e->a, Bloober);
    if (e->z) goto MirrorEnemyGfx;
    smb_compare(e, e->a, PiranhaPlant); // check for piranha plant object
    if (e->z) goto MirrorEnemyGfx;
    smb_compare(e, e->a, Podoboo); // check for podoboo object
    if (e->z) goto MirrorEnemyGfx;
    smb_compare(e, e->a, Spiny); // check for spiny object
    if ((!e->z)) goto ESRtnr;
    smb_compare(e, e->x, 0x05); // check spiny's state
    if ((!e->z)) goto CheckToMirrorLakitu;

ESRtnr: // check for princess/mushroom retainer object
    smb_compare(e, e->a, 0x15);
    if ((!e->z)) goto SpnySC;
    smb_set(e, &e->a, (uint8_t)0x42); // set horizontal flip on bottom right sprite
    smb_write(e, ((Sprite_Attributes + 20) + e->y), e->a); // note that palette bits were already set earlier

SpnySC: // if alternate enemy state set to 1 or 0, branch
    smb_compare(e, e->x, 0x02);
    if ((!e->c)) goto CheckToMirrorLakitu;

MirrorEnemyGfx:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)BowserGfxFlag)); // if enemy object is bowser, skip all of this
    if ((!e->z)) goto CheckToMirrorLakitu;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Sprite_Attributes + e->y))); // load attribute bits of first sprite
    smb_and(e, &e->a, (uint8_t)0b10100011);
    smb_write(e, (Sprite_Attributes + e->y), e->a); // save vertical flip, priority, and palette bits
    smb_write(e, ((Sprite_Attributes + 8) + e->y), e->a); // in left sprite column of enemy object OAM data
    smb_write(e, ((Sprite_Attributes + 16) + e->y), e->a);
    smb_or(e, &e->a, (uint8_t)0b01000000); // set horizontal flip
    smb_compare(e, e->x, 0x05); // check for state used by spiny's egg
    if ((!e->z)) goto EggExc;
    smb_or(e, &e->a, (uint8_t)0b10000000); // otherwise set vertical flip

EggExc: // set bits of right sprite column
    smb_write(e, ((Sprite_Attributes + 4) + e->y), e->a);
    smb_write(e, ((Sprite_Attributes + 12) + e->y), e->a); // of enemy object sprite data
    smb_write(e, ((Sprite_Attributes + 20) + e->y), e->a);
    smb_compare(e, e->x, 0x04); // check alternate enemy state
    if ((!e->z)) goto CheckToMirrorLakitu;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Attributes + 8) + e->y))); // get second row left sprite attributes
    smb_or(e, &e->a, (uint8_t)0b10000000);
    smb_write(e, ((Sprite_Attributes + 8) + e->y), e->a); // store bits with vertical flip in
    smb_write(e, ((Sprite_Attributes + 16) + e->y), e->a); // second and third row left sprites
    smb_or(e, &e->a, (uint8_t)0b01000000);
    smb_write(e, ((Sprite_Attributes + 12) + e->y), e->a); // store with horizontal and vertical flip in
    smb_write(e, ((Sprite_Attributes + 20) + e->y), e->a); // second and third row right sprites

CheckToMirrorLakitu:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xef)); // check for lakitu enemy object
    smb_compare(e, e->a, Lakitu);
    if ((!e->z)) goto CheckToMirrorJSpring;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)VerticalFlipFlag));
    if ((!e->z)) goto NVFLak;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Attributes + 16) + e->y))); // save vertical flip and palette bits
    smb_and(e, &e->a, (uint8_t)0b10000001); // in third row left sprite
    smb_write(e, ((Sprite_Attributes + 16) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Attributes + 20) + e->y))); // set horizontal flip and palette bits
    smb_or(e, &e->a, (uint8_t)0b01000001); // in third row right sprite
    smb_write(e, ((Sprite_Attributes + 20) + e->y), e->a);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)FrenzyEnemyTimer)); // check timer
    smb_compare(e, e->x, 0x10);
    if (e->c) goto SprObjectOffscrChk;
    smb_write(e, ((Sprite_Attributes + 12) + e->y), e->a); // otherwise set same for second row right sprite
    smb_and(e, &e->a, (uint8_t)0b10000001);
    smb_write(e, ((Sprite_Attributes + 8) + e->y), e->a); // preserve vertical flip and palette bits for left sprite
    if ((!e->c)) goto SprObjectOffscrChk;

NVFLak: // get first row left sprite attributes
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Sprite_Attributes + e->y)));
    smb_and(e, &e->a, (uint8_t)0b10000001);
    smb_write(e, (Sprite_Attributes + e->y), e->a); // save vertical flip and palette bits
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Attributes + 4) + e->y))); // get first row right sprite attributes
    smb_or(e, &e->a, (uint8_t)0b01000001); // set horizontal flip and palette bits
    smb_write(e, ((Sprite_Attributes + 4) + e->y), e->a); // note that vertical flip is left as-is

CheckToMirrorJSpring:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xef)); // check for jumpspring object (any frame)
    smb_compare(e, e->a, 0x18);
    if ((!e->c)) goto SprObjectOffscrChk;
    smb_set(e, &e->a, (uint8_t)0x82);
    smb_write(e, ((Sprite_Attributes + 8) + e->y), e->a); // set vertical flip and palette bits of
    smb_write(e, ((Sprite_Attributes + 16) + e->y), e->a); // second and third row left sprites
    smb_or(e, &e->a, (uint8_t)0b01000000);
    smb_write(e, ((Sprite_Attributes + 12) + e->y), e->a); // set, in addition to those, horizontal flip
    smb_write(e, ((Sprite_Attributes + 20) + e->y), e->a); // for second and third row right sprites

SprObjectOffscrChk:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get enemy buffer offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_OffscreenBits)); // check offscreen information
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1); // shift three times to the right
    smb_shr(e, &e->a, 1); // which puts d2 into carry
    smb_pha(e); // save to stack
    if ((!e->c)) goto LcChk;
    smb_set(e, &e->a, (uint8_t)0x04); // set for right column sprites
    smb_push_ret(e, 514); goto MoveESprColOffscreen; Return_514: // and move them offscreen

LcChk: // get from stack
    smb_pla(e);
    smb_shr(e, &e->a, 1); // move d3 to carry
    smb_pha(e); // save to stack
    if ((!e->c)) goto Row3C;
    smb_set(e, &e->a, (uint8_t)0x00); // set for left column sprites,
    smb_push_ret(e, 515); goto MoveESprColOffscreen; Return_515: // move them offscreen

Row3C: // get from stack again
    smb_pla(e);
    smb_shr(e, &e->a, 1); // move d5 to carry this time
    smb_shr(e, &e->a, 1);
    smb_pha(e); // save to stack again
    if ((!e->c)) goto Row23C;
    smb_set(e, &e->a, (uint8_t)0x10); // set for third row of sprites
    smb_push_ret(e, 516); goto MoveESprRowOffscreen; Return_516: // and move them offscreen

Row23C: // get from stack
    smb_pla(e);
    smb_shr(e, &e->a, 1); // move d6 into carry
    smb_pha(e); // save to stack
    if ((!e->c)) goto AllRowC;
    smb_set(e, &e->a, (uint8_t)0x08); // set for second and third rows
    smb_push_ret(e, 517); goto MoveESprRowOffscreen; Return_517: // move them offscreen

AllRowC: // get from stack once more
    smb_pla(e);
    smb_shr(e, &e->a, 1); // move d7 into carry
    if ((!e->c)) goto ExEGHandler;
    smb_push_ret(e, 518); goto MoveESprRowOffscreen; Return_518: // move all sprites offscreen (A should be 0 by now)
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_ID + e->x)));
    smb_compare(e, e->a, Podoboo); // check enemy identifier for podoboo
    if (e->z) goto ExEGHandler;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_HighPos + e->x))); // check high byte of vertical position
    smb_compare(e, e->a, 0x02); // if not yet past the bottom of the screen, branch
    if ((!e->z)) goto ExEGHandler;
    smb_push_ret(e, 519); goto EraseEnemyObject; Return_519: // what it says

ExEGHandler:
    goto Return;

//------------------------------------------------------------------------

DrawEnemyObjRow:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EnemyGraphicsTable + e->x))); // load two tiles of enemy graphics
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((EnemyGraphicsTable + 1) + e->x)));

DrawOneSpriteRow:
    smb_write(e, 0x01, e->a);
    goto DrawSpriteObject; // draw them

MoveESprRowOffscreen:
    e->c = (uint8_t)0; // add A to enemy object OAM data offset
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x)));
    smb_set(e, &e->y, (uint8_t)e->a); // use as offset
    smb_set(e, &e->a, (uint8_t)0xf8);
    goto DumpTwoSpr; // move first row of sprites offscreen

MoveESprColOffscreen:
    e->c = (uint8_t)0; // add A to enemy object OAM data offset
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x)));
    smb_set(e, &e->y, (uint8_t)e->a); // use as offset
    smb_push_ret(e, 520); goto MoveColOffscreen; Return_520: // move first and second row sprites in column offscreen
    smb_write(e, ((Sprite_Data + 16) + e->y), e->a); // move third row sprite in column offscreen
    goto Return;

//------------------------------------------------------------------------

DrawBlock:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Block_Rel_YPos)); // get relative vertical coordinate of block object
    smb_write(e, 0x02, e->a); // store here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Block_Rel_XPos)); // get relative horizontal coordinate of block object
    smb_write(e, 0x05, e->a); // store here
    smb_set(e, &e->a, (uint8_t)0x03);
    smb_write(e, 0x04, e->a); // set attribute byte here
    smb_shr(e, &e->a, 1);
    smb_write(e, 0x03, e->a); // set horizontal flip bit here (will not be used)
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Block_SprDataOffset + e->x))); // get sprite data offset
    smb_set(e, &e->x, (uint8_t)0x00); // reset X for use as offset to tile data

DBlkLoop: // get left tile number
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(DefaultBlockObjTiles + e->x)));
    smb_write(e, 0x00, e->a); // set here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((DefaultBlockObjTiles + 1) + e->x))); // get right tile number
    smb_push_ret(e, 521); goto DrawOneSpriteRow; Return_521: // do sub to write tile numbers to first row of sprites
    smb_compare(e, e->x, 0x04); // check incremented offset
    if ((!e->z)) goto DBlkLoop;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // get block object offset
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Block_SprDataOffset + e->x))); // get sprite data offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaType));
    smb_compare(e, e->a, 0x01); // check for ground level type area
    if (e->z) goto ChkRep;
    smb_set(e, &e->a, (uint8_t)0x86);
    smb_write(e, (Sprite_Tilenumber + e->y), e->a); // otherwise remove brick tiles with lines
    smb_write(e, ((Sprite_Tilenumber + 4) + e->y), e->a); // and replace then with lineless brick tiles

ChkRep: // check replacement metatile
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_Metatile + e->x)));
    smb_compare(e, e->a, 0xc4); // if not used block metatile, then
    if ((!e->z)) goto BlkOffscr;
    smb_set(e, &e->a, (uint8_t)0x87); // set A for used block tile
    smb_inc(e, &e->y); // increment Y to write to tile bytes
    smb_push_ret(e, 522); goto DumpFourSpr; Return_522: // do sub to dump into all four sprites
    smb_dec(e, &e->y); // return Y to original offset
    smb_set(e, &e->a, (uint8_t)0x03); // set palette bits
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)AreaType));
    smb_dec(e, &e->x); // check for ground level type area again
    if (e->z) goto SetBFlip;
    smb_shr(e, &e->a, 1); // otherwise set to $01

SetBFlip: // put block object offset back in X
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    smb_write(e, (Sprite_Attributes + e->y), e->a); // store attribute byte as-is in first sprite
    smb_or(e, &e->a, (uint8_t)0b01000000);
    smb_write(e, ((Sprite_Attributes + 4) + e->y), e->a); // set horizontal flip bit for second sprite
    smb_or(e, &e->a, (uint8_t)0b10000000);
    smb_write(e, ((Sprite_Attributes + 12) + e->y), e->a); // set both flip bits for fourth sprite
    smb_and(e, &e->a, (uint8_t)0b10000011);
    smb_write(e, ((Sprite_Attributes + 8) + e->y), e->a); // set vertical flip bit for third sprite

BlkOffscr: // get offscreen bits for block object
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Block_OffscreenBits));
    smb_pha(e); // save to stack
    smb_and(e, &e->a, (uint8_t)0b00000100); // check to see if d2 in offscreen bits are set
    if (e->z) goto PullOfsB;
    smb_set(e, &e->a, (uint8_t)0xf8); // move offscreen two OAMs
    smb_write(e, ((Sprite_Y_Position + 4) + e->y), e->a); // on the right side
    smb_write(e, ((Sprite_Y_Position + 12) + e->y), e->a);

PullOfsB: // pull offscreen bits from stack
    smb_pla(e);

ChkLeftCo: // check to see if d3 in offscreen bits are set
    smb_and(e, &e->a, (uint8_t)0b00001000);
    if (e->z) goto ExDBlk;

MoveColOffscreen:
    smb_set(e, &e->a, (uint8_t)0xf8); // move offscreen two OAMs
    smb_write(e, (Sprite_Y_Position + e->y), e->a); // on the left side (or two rows of enemy on either side
    smb_write(e, ((Sprite_Y_Position + 8) + e->y), e->a); // if branched here from enemy graphics handler)

ExDBlk:
    goto Return;

//------------------------------------------------------------------------

DrawBrickChunks:
    smb_set(e, &e->a, (uint8_t)0x02); // set palette bits here
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)0x75); // set tile number for ball (something residual, likely)
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->y, 0x05); // if end-of-level routine running,
    if (e->z) goto DChunks;
    smb_set(e, &e->a, (uint8_t)0x03); // otherwise set different palette bits
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)0x84); // and set tile number for brick chunks

DChunks: // get OAM data offset
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Block_SprDataOffset + e->x)));
    smb_inc(e, &e->y); // increment to start with tile bytes in OAM
    smb_push_ret(e, 523); goto DumpFourSpr; Return_523: // do sub to dump tile number into all four sprites
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1); // move low nybble to high
    smb_shl(e, &e->a, 1);
    smb_and(e, &e->a, (uint8_t)0xc0); // get what was originally d3-d2 of low nybble
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // add palette bits
    smb_inc(e, &e->y); // increment offset for attribute bytes
    smb_push_ret(e, 524); goto DumpFourSpr; Return_524: // do sub to dump attribute data into all four sprites
    smb_dec(e, &e->y);
    smb_dec(e, &e->y); // decrement offset to Y coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Block_Rel_YPos)); // get first block object's relative vertical coordinate
    smb_push_ret(e, 525); goto DumpTwoSpr; Return_525: // do sub to dump current Y coordinate into two sprites
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Block_Rel_XPos)); // get first block object's relative horizontal coordinate
    smb_write(e, (Sprite_X_Position + e->y), e->a); // save into X coordinate of first sprite
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_Orig_XPos + e->x))); // get original horizontal coordinate
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_X_Pos)); // subtract coordinate of left side from original coordinate
    smb_write(e, 0x00, e->a); // store result as relative horizontal coordinate of original
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Block_Rel_XPos)); // get difference of relative positions of original - current
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // add original relative position to result
    smb_add(e, &e->a, (uint8_t)0x06); // plus 6 pixels to position second brick chunk correctly
    smb_write(e, ((Sprite_X_Position + 4) + e->y), e->a); // save into X coordinate of second sprite
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_Rel_YPos + 1))); // get second block object's relative vertical coordinate
    smb_write(e, ((Sprite_Y_Position + 8) + e->y), e->a);
    smb_write(e, ((Sprite_Y_Position + 12) + e->y), e->a); // dump into Y coordinates of third and fourth sprites
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_Rel_XPos + 1))); // get second block object's relative horizontal coordinate
    smb_write(e, ((Sprite_X_Position + 8) + e->y), e->a); // save into X coordinate of third sprite
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // use original relative horizontal position
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Block_Rel_XPos + 1))); // get difference of relative positions of original - current
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // add original relative position to result
    smb_add(e, &e->a, (uint8_t)0x06); // plus 6 pixels to position fourth brick chunk correctly
    smb_write(e, ((Sprite_X_Position + 12) + e->y), e->a); // save into X coordinate of fourth sprite
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Block_OffscreenBits)); // get offscreen bits for block object
    smb_push_ret(e, 526); goto ChkLeftCo; Return_526: // do sub to move left half of sprites offscreen if necessary
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Block_OffscreenBits)); // get offscreen bits again
    smb_shl(e, &e->a, 1); // shift d7 into carry
    if ((!e->c)) goto ChnkOfs;
    smb_set(e, &e->a, (uint8_t)0xf8);
    smb_push_ret(e, 527); goto DumpTwoSpr; Return_527: // otherwise move top sprites offscreen

ChnkOfs: // if relative position on left side of screen,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    if ((!e->n)) goto ExBCDr;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Sprite_X_Position + e->y))); // otherwise compare left-side X coordinate
    smb_compare(e, e->a, smb_read(e, (uint16_t)((Sprite_X_Position + 4) + e->y))); // to right-side X coordinate
    if ((!e->c)) goto ExBCDr;
    smb_set(e, &e->a, (uint8_t)0xf8); // otherwise move right half of sprites offscreen
    smb_write(e, ((Sprite_Y_Position + 4) + e->y), e->a);
    smb_write(e, ((Sprite_Y_Position + 12) + e->y), e->a);

ExBCDr: // leave
    goto Return;

//------------------------------------------------------------------------

DrawFireball:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(FBall_SprDataOffset + e->x))); // get fireball's sprite data offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Fireball_Rel_YPos)); // get relative vertical coordinate
    smb_write(e, (Sprite_Y_Position + e->y), e->a); // store as sprite Y coordinate
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Fireball_Rel_XPos)); // get relative horizontal coordinate
    smb_write(e, (Sprite_X_Position + e->y), e->a); // store as sprite X coordinate, then do shared code

DrawFirebar:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter)); // get frame counter
    smb_shr(e, &e->a, 1); // divide by four
    smb_shr(e, &e->a, 1);
    smb_pha(e); // save result to stack
    smb_and(e, &e->a, (uint8_t)0x01); // mask out all but last bit
    smb_xor(e, &e->a, (uint8_t)0x64); // set either tile $64 or $65 as fireball tile
    smb_write(e, (Sprite_Tilenumber + e->y), e->a); // thus tile changes every four frames
    smb_pla(e); // get from stack
    smb_shr(e, &e->a, 1); // divide by four again
    smb_shr(e, &e->a, 1);
    smb_set(e, &e->a, (uint8_t)0x02); // load value $02 to set palette in attrib byte
    if ((!e->c)) goto FireA;
    smb_or(e, &e->a, (uint8_t)0b11000000); // otherwise flip both ways every eight frames

FireA: // store attribute byte and leave
    smb_write(e, (Sprite_Attributes + e->y), e->a);
    goto Return;

//------------------------------------------------------------------------

DrawExplosion_Fireball:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Alt_SprDataOffset + e->x))); // get OAM data offset of alternate sort for fireball's explosion
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Fireball_State + e->x))); // load fireball state
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)(Fireball_State + e->x), &tmp); smb_inc(e, p_tmp); } // increment state for next frame
    smb_shr(e, &e->a, 1); // divide by 2
    smb_and(e, &e->a, (uint8_t)0b00000111); // mask out all but d3-d1
    smb_compare(e, e->a, 0x03); // check to see if time to kill fireball
    if (e->c) goto KillFireBall;

DrawExplosion_Fireworks:
    smb_set(e, &e->x, (uint8_t)e->a); // use whatever's in A for offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ExplosionTiles + e->x))); // get tile number using offset
    smb_inc(e, &e->y); // increment Y (contains sprite data offset)
    smb_push_ret(e, 528); goto DumpFourSpr; Return_528: // and dump into tile number part of sprite data
    smb_dec(e, &e->y); // decrement Y so we have the proper offset again
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // return enemy object buffer offset to X
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Fireball_Rel_YPos)); // get relative vertical coordinate
    e->c = (uint8_t)1; // subtract four pixels vertically
    smb_sub(e, &e->a, (uint8_t)0x04); // for first and third sprites
    smb_write(e, (Sprite_Y_Position + e->y), e->a);
    smb_write(e, ((Sprite_Y_Position + 8) + e->y), e->a);
    e->c = (uint8_t)0; // add eight pixels vertically
    smb_add(e, &e->a, (uint8_t)0x08); // for second and fourth sprites
    smb_write(e, ((Sprite_Y_Position + 4) + e->y), e->a);
    smb_write(e, ((Sprite_Y_Position + 12) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Fireball_Rel_XPos)); // get relative horizontal coordinate
    e->c = (uint8_t)1; // subtract four pixels horizontally
    smb_sub(e, &e->a, (uint8_t)0x04); // for first and second sprites
    smb_write(e, (Sprite_X_Position + e->y), e->a);
    smb_write(e, ((Sprite_X_Position + 4) + e->y), e->a);
    e->c = (uint8_t)0; // add eight pixels horizontally
    smb_add(e, &e->a, (uint8_t)0x08); // for third and fourth sprites
    smb_write(e, ((Sprite_X_Position + 8) + e->y), e->a);
    smb_write(e, ((Sprite_X_Position + 12) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)0x02); // set palette attributes for all sprites, but
    smb_write(e, (Sprite_Attributes + e->y), e->a); // set no flip at all for first sprite
    smb_set(e, &e->a, (uint8_t)0x82);
    smb_write(e, ((Sprite_Attributes + 4) + e->y), e->a); // set vertical flip for second sprite
    smb_set(e, &e->a, (uint8_t)0x42);
    smb_write(e, ((Sprite_Attributes + 8) + e->y), e->a); // set horizontal flip for third sprite
    smb_set(e, &e->a, (uint8_t)0xc2);
    smb_write(e, ((Sprite_Attributes + 12) + e->y), e->a); // set both flips for fourth sprite
    goto Return; // we are done

//------------------------------------------------------------------------

KillFireBall:
    smb_set(e, &e->a, (uint8_t)0x00); // clear fireball state to kill it
    smb_write(e, (Fireball_State + e->x), e->a);
    goto Return;

//------------------------------------------------------------------------

DrawSmallPlatform:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Enemy_SprDataOffset + e->x))); // get OAM data offset
    smb_set(e, &e->a, (uint8_t)0x5b); // load tile number for small platforms
    smb_inc(e, &e->y); // increment offset for tile numbers
    smb_push_ret(e, 529); goto DumpSixSpr; Return_529: // dump tile number into all six sprites
    smb_inc(e, &e->y); // increment offset for attributes
    smb_set(e, &e->a, (uint8_t)0x02); // load palette controls
    smb_push_ret(e, 530); goto DumpSixSpr; Return_530: // dump attributes into all six sprites
    smb_dec(e, &e->y); // decrement for original offset
    smb_dec(e, &e->y);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_Rel_XPos)); // get relative horizontal coordinate
    smb_write(e, (Sprite_X_Position + e->y), e->a);
    smb_write(e, ((Sprite_X_Position + 12) + e->y), e->a); // dump as X coordinate into first and fourth sprites
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // add eight pixels
    smb_write(e, ((Sprite_X_Position + 4) + e->y), e->a); // dump into second and fifth sprites
    smb_write(e, ((Sprite_X_Position + 16) + e->y), e->a);
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x08); // add eight more pixels
    smb_write(e, ((Sprite_X_Position + 8) + e->y), e->a); // dump into third and sixth sprites
    smb_write(e, ((Sprite_X_Position + 20) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Enemy_Y_Position + e->x))); // get vertical coordinate
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_pha(e); // save to stack
    smb_compare(e, e->x, 0x20); // if vertical coordinate below status bar,
    if (e->c) goto TopSP;
    smb_set(e, &e->a, (uint8_t)0xf8); // otherwise move first three sprites offscreen

TopSP: // dump vertical coordinate into Y coordinates
    smb_push_ret(e, 531); goto DumpThreeSpr; Return_531:
    smb_pla(e); // pull from stack
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x80); // add 128 pixels
    smb_set(e, &e->x, (uint8_t)e->a);
    smb_compare(e, e->x, 0x20); // if below status bar (taking wrap into account)
    if (e->c) goto BotSP;
    smb_set(e, &e->a, (uint8_t)0xf8); // otherwise move last three sprites offscreen

BotSP: // dump vertical coordinate + 128 pixels
    smb_write(e, ((Sprite_Y_Position + 12) + e->y), e->a);
    smb_write(e, ((Sprite_Y_Position + 16) + e->y), e->a); // into Y coordinates
    smb_write(e, ((Sprite_Y_Position + 20) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Enemy_OffscreenBits)); // get offscreen bits
    smb_pha(e); // save to stack
    smb_and(e, &e->a, (uint8_t)0b00001000); // check d3
    if (e->z) goto SOfs;
    smb_set(e, &e->a, (uint8_t)0xf8); // if d3 was set, move first and
    smb_write(e, (Sprite_Y_Position + e->y), e->a); // fourth sprites offscreen
    smb_write(e, ((Sprite_Y_Position + 12) + e->y), e->a);

SOfs: // move out and back into stack
    smb_pla(e);
    smb_pha(e);
    smb_and(e, &e->a, (uint8_t)0b00000100); // check d2
    if (e->z) goto SOfs2;
    smb_set(e, &e->a, (uint8_t)0xf8); // if d2 was set, move second and
    smb_write(e, ((Sprite_Y_Position + 4) + e->y), e->a); // fifth sprites offscreen
    smb_write(e, ((Sprite_Y_Position + 16) + e->y), e->a);

SOfs2: // get from stack
    smb_pla(e);
    smb_and(e, &e->a, (uint8_t)0b00000010); // check d1
    if (e->z) goto ExSPl;
    smb_set(e, &e->a, (uint8_t)0xf8); // if d1 was set, move third and
    smb_write(e, ((Sprite_Y_Position + 8) + e->y), e->a); // sixth sprites offscreen
    smb_write(e, ((Sprite_Y_Position + 20) + e->y), e->a);

ExSPl: // get enemy object offset and leave
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

DrawBubble:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_Y_HighPos)); // if player's vertical high position
    smb_dec(e, &e->y); // not within screen, skip all of this
    if ((!e->z)) goto ExDBub;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Bubble_OffscreenBits)); // check air bubble's offscreen bits
    smb_and(e, &e->a, (uint8_t)0b00001000);
    if ((!e->z)) goto ExDBub;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)(Bubble_SprDataOffset + e->x))); // get air bubble's OAM data offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Bubble_Rel_XPos)); // get relative horizontal coordinate
    smb_write(e, (Sprite_X_Position + e->y), e->a); // store as X coordinate here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Bubble_Rel_YPos)); // get relative vertical coordinate
    smb_write(e, (Sprite_Y_Position + e->y), e->a); // store as Y coordinate here
    smb_set(e, &e->a, (uint8_t)0x74);
    smb_write(e, (Sprite_Tilenumber + e->y), e->a); // put air bubble tile into OAM data
    smb_set(e, &e->a, (uint8_t)0x02);
    smb_write(e, (Sprite_Attributes + e->y), e->a); // set attribute byte

ExDBub: // leave
    goto Return;

//------------------------------------------------------------------------

PlayerGfxHandler:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)InjuryTimer)); // if player's injured invincibility timer
    if (e->z) goto CntPl;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_shr(e, &e->a, 1); // otherwise check frame counter and branch
    if (e->c) goto ExPGH;

CntPl: // if executing specific game engine routine,
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->a, 0x0b); // branch ahead to some other part
    if (e->z) goto PlayerKilled;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerChangeSizeFlag)); // if grow/shrink flag set
    if ((!e->z)) goto DoChangeSize;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)SwimmingFlag)); // if swimming flag set, branch to
    if (e->z) goto FindPlayerAction;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_State));
    smb_compare(e, e->a, 0x00); // if player status normal,
    if (e->z) goto FindPlayerAction;
    smb_push_ret(e, 532); goto FindPlayerAction; Return_532: // otherwise jump and return
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b00000100); // check frame counter for d2 set (8 frames every
    if ((!e->z)) goto ExPGH;
    smb_set(e, &e->x, (uint8_t)e->a); // initialize X to zero
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_SprDataOffset)); // get player sprite data offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerFacingDir)); // get player's facing direction
    smb_shr(e, &e->a, 1);
    if (e->c) goto SwimKT;
    smb_inc(e, &e->y);
    smb_inc(e, &e->y); // otherwise move to next OAM data
    smb_inc(e, &e->y);
    smb_inc(e, &e->y);

SwimKT: // check player's size
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerSize));
    if (e->z) goto BigKTS;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Tilenumber + 24) + e->y))); // check tile number of seventh/eighth sprite
    smb_compare(e, e->a, smb_read(e, (uint16_t)SwimTileRepOffset)); // against tile number in player graphics table
    if (e->z) goto ExPGH;
    smb_inc(e, &e->x); // otherwise increment X for second tile

BigKTS: // overwrite tile number in sprite 7/8
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SwimKickTileNum + e->x)));
    smb_write(e, ((Sprite_Tilenumber + 24) + e->y), e->a); // to animate player's feet when swimming

ExPGH: // then leave
    goto Return;

//------------------------------------------------------------------------

FindPlayerAction:
    smb_push_ret(e, 533); goto ProcessPlayerAction; Return_533: // find proper offset to graphics table by player's actions
    goto PlayerGfxProcessing; // draw player, then process for fireball throwing

DoChangeSize:
    smb_push_ret(e, 534); goto HandleChangeSize; Return_534: // find proper offset to graphics table for grow/shrink
    goto PlayerGfxProcessing; // draw player, then process for fireball throwing

PlayerKilled:
    smb_set(e, &e->y, (uint8_t)0x0e); // load offset for player killed
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerGfxTblOffsets + e->y))); // get offset to graphics table

PlayerGfxProcessing:
    smb_write(e, PlayerGfxOffset, e->a); // store offset to graphics table here
    smb_set(e, &e->a, (uint8_t)0x04);
    smb_push_ret(e, 535); goto RenderPlayerSub; Return_535: // draw player based on offset loaded
    smb_push_ret(e, 536); goto ChkForPlayerAttrib; Return_536: // set horizontal flip bits as necessary
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FireballThrowingTimer));
    if (e->z) goto PlayerOffscreenChk;
    smb_set(e, &e->y, (uint8_t)0x00); // set value to initialize by default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerAnimTimer)); // get animation frame timer
    smb_compare(e, e->a, smb_read(e, (uint16_t)FireballThrowingTimer)); // compare to fireball throw timer
    smb_write(e, FireballThrowingTimer, e->y); // initialize fireball throw timer
    if (e->c) goto PlayerOffscreenChk;
    smb_write(e, FireballThrowingTimer, e->a); // otherwise store animation timer into fireball throw timer
    smb_set(e, &e->y, (uint8_t)0x07); // load offset for throwing
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerGfxTblOffsets + e->y))); // get offset to graphics table
    smb_write(e, PlayerGfxOffset, e->a); // store it for use later
    smb_set(e, &e->y, (uint8_t)0x04); // set to update four sprite rows by default
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Speed));
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Left_Right_Buttons)); // check for horizontal speed or left/right button press
    if (e->z) goto SUpdR;
    smb_dec(e, &e->y); // otherwise set to update only three sprite rows

SUpdR: // save in A for use
    smb_set(e, &e->a, (uint8_t)e->y);
    smb_push_ret(e, 537); goto RenderPlayerSub; Return_537: // in sub, draw player object again

PlayerOffscreenChk:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_OffscreenBits)); // get player's offscreen bits
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1); // move vertical bits to low nybble
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_write(e, 0x00, e->a); // store here
    smb_set(e, &e->x, (uint8_t)0x03); // check all four rows of player sprites
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_SprDataOffset)); // get player's sprite data offset
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x18); // add 24 bytes to start at bottom row
    smb_set(e, &e->y, (uint8_t)e->a); // set as offset here

PROfsLoop: // load offscreen Y coordinate just in case
    smb_set(e, &e->a, (uint8_t)0xf8);
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x00, &tmp); smb_shr(e, p_tmp, 1); } // shift bit into carry
    if ((!e->c)) goto NPROffscr;
    smb_push_ret(e, 538); goto DumpTwoSpr; Return_538: // otherwise dump offscreen Y coordinate into sprite data

NPROffscr:
    smb_set(e, &e->a, (uint8_t)e->y);
    e->c = (uint8_t)1; // subtract eight bytes to do
    smb_sub(e, &e->a, (uint8_t)0x08); // next row up
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_dec(e, &e->x); // decrement row counter
    if ((!e->n)) goto PROfsLoop;
    goto Return; // then we are done!

//------------------------------------------------------------------------

DrawPlayer_Intermediate:
    smb_set(e, &e->x, (uint8_t)0x05); // store data into zero page memory

PIntLoop: // load data to display player as he always
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(IntermediatePlayerData + e->x)));
    smb_write(e, (0x02 + e->x), e->a); // appears on world/lives display
    smb_dec(e, &e->x);
    if ((!e->n)) goto PIntLoop;
    smb_set(e, &e->x, (uint8_t)0xb8); // load offset for small standing
    smb_set(e, &e->y, (uint8_t)0x04); // load sprite data offset
    smb_push_ret(e, 539); goto DrawPlayerLoop; Return_539: // draw player accordingly
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(Sprite_Attributes + 36))); // get empty sprite attributes
    smb_or(e, &e->a, (uint8_t)0b01000000); // set horizontal flip bit for bottom-right sprite
    smb_write(e, (Sprite_Attributes + 32), e->a); // store and leave
    goto Return;

//------------------------------------------------------------------------

RenderPlayerSub:
    smb_write(e, 0x07, e->a); // store number of rows of sprites to draw
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Rel_XPos));
    smb_write(e, Player_Pos_ForScroll, e->a); // store player's relative horizontal position
    smb_write(e, 0x05, e->a); // store it here also
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Rel_YPos));
    smb_write(e, 0x02, e->a); // store player's vertical position
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerFacingDir));
    smb_write(e, 0x03, e->a); // store player's facing direction
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_SprAttrib));
    smb_write(e, 0x04, e->a); // store player's sprite attributes
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)PlayerGfxOffset)); // load graphics table offset
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_SprDataOffset)); // get player's sprite data offset

DrawPlayerLoop:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerGraphicsTable + e->x))); // load player's left side
    smb_write(e, 0x00, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PlayerGraphicsTable + 1) + e->x))); // now load right side
    smb_push_ret(e, 540); goto DrawOneSpriteRow; Return_540:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)0x07, &tmp); smb_dec(e, p_tmp); } // decrement rows of sprites to draw
    if ((!e->z)) goto DrawPlayerLoop;
    goto Return;

//------------------------------------------------------------------------

ProcessPlayerAction:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_State)); // get player's state
    smb_compare(e, e->a, 0x03);
    if (e->z) goto ActionClimbing;
    smb_compare(e, e->a, 0x02);
    if (e->z) goto ActionFalling;
    smb_compare(e, e->a, 0x01);
    if ((!e->z)) goto ProcOnGroundActs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)SwimmingFlag));
    if ((!e->z)) goto ActionSwimming;
    smb_set(e, &e->y, (uint8_t)0x06); // load offset for crouching
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CrouchingFlag)); // get crouching flag
    if ((!e->z)) goto NonAnimatedActs;
    smb_set(e, &e->y, (uint8_t)0x00); // otherwise load offset for jumping
    goto NonAnimatedActs; // go to get offset to graphics table

ProcOnGroundActs:
    smb_set(e, &e->y, (uint8_t)0x06); // load offset for crouching
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)CrouchingFlag)); // get crouching flag
    if ((!e->z)) goto NonAnimatedActs;
    smb_set(e, &e->y, (uint8_t)0x02); // load offset for standing
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_X_Speed)); // check player's horizontal speed
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Left_Right_Buttons)); // and left/right controller bits
    if (e->z) goto NonAnimatedActs;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_XSpeedAbsolute)); // load walking/running speed
    smb_compare(e, e->a, 0x09);
    if ((!e->c)) goto ActionWalkRun;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_MovingDir)); // otherwise check to see if moving direction
    smb_and(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerFacingDir)); // and facing direction are the same
    if ((!e->z)) goto ActionWalkRun;
    smb_inc(e, &e->y); // otherwise increment to skid offset ($03)

NonAnimatedActs:
    smb_push_ret(e, 541); goto GetGfxOffsetAdder; Return_541: // do a sub here to get offset adder for graphics table
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, PlayerAnimCtrl, e->a); // initialize animation frame control
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerGfxTblOffsets + e->y))); // load offset to graphics table using size as offset
    goto Return;

//------------------------------------------------------------------------

ActionFalling:
    smb_set(e, &e->y, (uint8_t)0x04); // load offset for walking/running
    smb_push_ret(e, 542); goto GetGfxOffsetAdder; Return_542: // get offset to graphics table
    goto GetCurrentAnimOffset; // execute instructions for falling state

ActionWalkRun:
    smb_set(e, &e->y, (uint8_t)0x04); // load offset for walking/running
    smb_push_ret(e, 543); goto GetGfxOffsetAdder; Return_543: // get offset to graphics table
    goto FourFrameExtent; // execute instructions for normal state

ActionClimbing:
    smb_set(e, &e->y, (uint8_t)0x05); // load offset for climbing
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Player_Y_Speed)); // check player's vertical speed
    if (e->z) goto NonAnimatedActs;
    smb_push_ret(e, 544); goto GetGfxOffsetAdder; Return_544: // otherwise get offset for graphics table
    goto ThreeFrameExtent; // then skip ahead to more code

ActionSwimming:
    smb_set(e, &e->y, (uint8_t)0x01); // load offset for swimming
    smb_push_ret(e, 545); goto GetGfxOffsetAdder; Return_545:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)JumpSwimTimer)); // check jump/swim timer
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerAnimCtrl)); // and animation frame control
    if ((!e->z)) goto FourFrameExtent;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)A_B_Buttons));
    smb_shl(e, &e->a, 1); // check for A button pressed
    if (e->c) goto FourFrameExtent;

GetCurrentAnimOffset:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerAnimCtrl)); // get animation frame control
    goto GetOffsetFromAnimCtrl; // jump to get proper offset to graphics table

FourFrameExtent:
    smb_set(e, &e->a, (uint8_t)0x03); // load upper extent for frame control
    goto AnimationControl; // jump to get offset and animate player object

ThreeFrameExtent:
    smb_set(e, &e->a, (uint8_t)0x02); // load upper extent for frame control for climbing

AnimationControl:
    smb_write(e, 0x00, e->a); // store upper extent here
    smb_push_ret(e, 546); goto GetCurrentAnimOffset; Return_546: // get proper offset to graphics table
    smb_pha(e); // save offset to stack
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerAnimTimer)); // load animation frame timer
    if ((!e->z)) goto ExAnimC;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerAnimTimerSet)); // get animation frame timer amount
    smb_write(e, PlayerAnimTimer, e->a); // and set timer accordingly
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerAnimCtrl));
    e->c = (uint8_t)0; // add one to animation frame control
    smb_add(e, &e->a, (uint8_t)0x01);
    smb_compare(e, e->a, smb_read(e, (uint16_t)0x00)); // compare to upper extent
    if ((!e->c)) goto SetAnimC;
    smb_set(e, &e->a, (uint8_t)0x00); // otherwise initialize frame control

SetAnimC: // store as new animation frame control
    smb_write(e, PlayerAnimCtrl, e->a);

ExAnimC: // get offset to graphics table from stack and leave
    smb_pla(e);
    goto Return;

//------------------------------------------------------------------------

GetGfxOffsetAdder:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerSize)); // get player's size
    if (e->z) goto SzOfs;
    smb_set(e, &e->a, (uint8_t)e->y); // for big player
    e->c = (uint8_t)0; // otherwise add eight bytes to offset
    smb_add(e, &e->a, (uint8_t)0x08); // for small player
    smb_set(e, &e->y, (uint8_t)e->a);

SzOfs: // go back
    goto Return;

//------------------------------------------------------------------------

HandleChangeSize:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)PlayerAnimCtrl)); // get animation frame control
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)FrameCounter));
    smb_and(e, &e->a, (uint8_t)0b00000011); // get frame counter and execute this code every
    if ((!e->z)) goto GorSLog;
    smb_inc(e, &e->y); // increment frame control
    smb_compare(e, e->y, 0x0a); // check for preset upper extent
    if ((!e->c)) goto CSzNext;
    smb_set(e, &e->y, (uint8_t)0x00); // otherwise initialize both grow/shrink flag
    smb_write(e, PlayerChangeSizeFlag, e->y); // and animation frame control

CSzNext: // store proper frame control
    smb_write(e, PlayerAnimCtrl, e->y);

GorSLog: // get player's size
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerSize));
    if ((!e->z)) goto ShrinkPlayer;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ChangeSizeOffsetAdder + e->y))); // get offset adder based on frame control as offset
    smb_set(e, &e->y, (uint8_t)0x0f); // load offset for player growing

GetOffsetFromAnimCtrl:
    smb_shl(e, &e->a, 1); // multiply animation frame control
    smb_shl(e, &e->a, 1); // by eight to get proper amount
    smb_shl(e, &e->a, 1); // to add to our offset
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerGfxTblOffsets + e->y))); // add to offset to graphics table
    goto Return; // and return with result in A

//------------------------------------------------------------------------

ShrinkPlayer:
    smb_set(e, &e->a, (uint8_t)e->y); // add ten bytes to frame control as offset
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)0x0a); // this thing apparently uses two of the swimming frames
    smb_set(e, &e->x, (uint8_t)e->a); // to draw the player shrinking
    smb_set(e, &e->y, (uint8_t)0x09); // load offset for small player swimming
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ChangeSizeOffsetAdder + e->x))); // get what would normally be offset adder
    if ((!e->z)) goto ShrPlF;
    smb_set(e, &e->y, (uint8_t)0x01); // otherwise load offset for big player swimming

ShrPlF: // get offset to graphics table based on offset loaded
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PlayerGfxTblOffsets + e->y)));
    goto Return; // and leave

//------------------------------------------------------------------------

ChkForPlayerAttrib:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Player_SprDataOffset)); // get sprite data offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)GameEngineSubroutine));
    smb_compare(e, e->a, 0x0b); // if executing specific game engine routine,
    if (e->z) goto KilledAtt;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PlayerGfxOffset)); // get graphics table offset
    smb_compare(e, e->a, 0x50);
    if (e->z) goto C_S_IGAtt;
    smb_compare(e, e->a, 0xb8); // or intermediate growing offset,
    if (e->z) goto C_S_IGAtt;
    smb_compare(e, e->a, 0xc0); // fourth row OAM attributes only
    if (e->z) goto C_S_IGAtt;
    smb_compare(e, e->a, 0xc8);
    if ((!e->z)) goto ExPlyrAt;

KilledAtt:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Attributes + 16) + e->y)));
    smb_and(e, &e->a, (uint8_t)0b00111111); // mask out horizontal and vertical flip bits
    smb_write(e, ((Sprite_Attributes + 16) + e->y), e->a); // for third row sprites and save
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Attributes + 20) + e->y)));
    smb_and(e, &e->a, (uint8_t)0b00111111);
    smb_or(e, &e->a, (uint8_t)0b01000000); // set horizontal flip bit for second
    smb_write(e, ((Sprite_Attributes + 20) + e->y), e->a); // sprite in the third row

C_S_IGAtt:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Attributes + 24) + e->y)));
    smb_and(e, &e->a, (uint8_t)0b00111111); // mask out horizontal and vertical flip bits
    smb_write(e, ((Sprite_Attributes + 24) + e->y), e->a); // for fourth row sprites and save
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((Sprite_Attributes + 28) + e->y)));
    smb_and(e, &e->a, (uint8_t)0b00111111);
    smb_or(e, &e->a, (uint8_t)0b01000000); // set horizontal flip bit for second
    smb_write(e, ((Sprite_Attributes + 28) + e->y), e->a); // sprite in the fourth row

ExPlyrAt: // leave
    goto Return;

//------------------------------------------------------------------------

RelativePlayerPosition:
    smb_set(e, &e->x, (uint8_t)0x00); // set offsets for relative cooordinates
    smb_set(e, &e->y, (uint8_t)0x00); // routine to correspond to player object
    goto RelWOfs; // get the coordinates

RelativeBubblePosition:
    smb_set(e, &e->y, (uint8_t)0x01); // set for air bubble offsets
    smb_push_ret(e, 547); goto GetProperObjOffset; Return_547: // modify X to get proper air bubble offset
    smb_set(e, &e->y, (uint8_t)0x03);
    goto RelWOfs; // get the coordinates

RelativeFireballPosition:
    smb_set(e, &e->y, (uint8_t)0x00); // set for fireball offsets
    smb_push_ret(e, 548); goto GetProperObjOffset; Return_548: // modify X to get proper fireball offset
    smb_set(e, &e->y, (uint8_t)0x02);

RelWOfs: // get the coordinates
    smb_push_ret(e, 549); goto GetObjRelativePosition; Return_549:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // return original offset
    goto Return; // leave

//------------------------------------------------------------------------

RelativeMiscPosition:
    smb_set(e, &e->y, (uint8_t)0x02); // set for misc object offsets
    smb_push_ret(e, 550); goto GetProperObjOffset; Return_550: // modify X to get proper misc object offset
    smb_set(e, &e->y, (uint8_t)0x06);
    goto RelWOfs; // get the coordinates

RelativeEnemyPosition:
    smb_set(e, &e->a, (uint8_t)0x01); // get coordinates of enemy object
    smb_set(e, &e->y, (uint8_t)0x01); // relative to the screen
    goto VariableObjOfsRelPos;

RelativeBlockPosition:
    smb_set(e, &e->a, (uint8_t)0x09); // get coordinates of one block object
    smb_set(e, &e->y, (uint8_t)0x04); // relative to the screen
    smb_push_ret(e, 551); goto VariableObjOfsRelPos; Return_551:
    smb_inc(e, &e->x); // adjust offset for other block object if any
    smb_inc(e, &e->x);
    smb_set(e, &e->a, (uint8_t)0x09);
    smb_inc(e, &e->y); // adjust other and get coordinates for other one

VariableObjOfsRelPos:
    smb_write(e, 0x00, e->x); // store value to add to A here
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // add A to value stored
    smb_set(e, &e->x, (uint8_t)e->a); // use as enemy offset
    smb_push_ret(e, 552); goto GetObjRelativePosition; Return_552:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset)); // reload old object offset and leave
    goto Return;

//------------------------------------------------------------------------

GetObjRelativePosition:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_Position + e->x))); // load vertical coordinate low
    smb_write(e, (SprObject_Rel_YPos + e->y), e->a); // store here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_X_Position + e->x))); // load horizontal coordinate
    e->c = (uint8_t)1; // subtract left edge coordinate
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)ScreenLeft_X_Pos));
    smb_write(e, (SprObject_Rel_XPos + e->y), e->a); // store result here
    goto Return;

//------------------------------------------------------------------------

GetPlayerOffscreenBits:
    smb_set(e, &e->x, (uint8_t)0x00); // set offsets for player-specific variables
    smb_set(e, &e->y, (uint8_t)0x00); // and get offscreen information about player
    goto GetOffScreenBitsSet;

GetFireballOffscreenBits:
    smb_set(e, &e->y, (uint8_t)0x00); // set for fireball offsets
    smb_push_ret(e, 553); goto GetProperObjOffset; Return_553: // modify X to get proper fireball offset
    smb_set(e, &e->y, (uint8_t)0x02); // set other offset for fireball's offscreen bits
    goto GetOffScreenBitsSet; // and get offscreen information about fireball

GetBubbleOffscreenBits:
    smb_set(e, &e->y, (uint8_t)0x01); // set for air bubble offsets
    smb_push_ret(e, 554); goto GetProperObjOffset; Return_554: // modify X to get proper air bubble offset
    smb_set(e, &e->y, (uint8_t)0x03); // set other offset for airbubble's offscreen bits
    goto GetOffScreenBitsSet; // and get offscreen information about air bubble

GetMiscOffscreenBits:
    smb_set(e, &e->y, (uint8_t)0x02); // set for misc object offsets
    smb_push_ret(e, 555); goto GetProperObjOffset; Return_555: // modify X to get proper misc object offset
    smb_set(e, &e->y, (uint8_t)0x06); // set other offset for misc object's offscreen bits
    goto GetOffScreenBitsSet; // and get offscreen information about misc object

GetProperObjOffset:
    smb_set(e, &e->a, (uint8_t)e->x); // move offset to A
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ObjOffsetData + e->y))); // add amount of bytes to offset depending on setting in Y
    smb_set(e, &e->x, (uint8_t)e->a); // put back in X and leave
    goto Return;

//------------------------------------------------------------------------

GetEnemyOffscreenBits:
    smb_set(e, &e->a, (uint8_t)0x01); // set A to add 1 byte in order to get enemy offset
    smb_set(e, &e->y, (uint8_t)0x01); // set Y to put offscreen bits in Enemy_OffscreenBits
    goto SetOffscrBitsOffset;

GetBlockOffscreenBits:
    smb_set(e, &e->a, (uint8_t)0x09); // set A to add 9 bytes in order to get block obj offset
    smb_set(e, &e->y, (uint8_t)0x04); // set Y to put offscreen bits in Block_OffscreenBits

SetOffscrBitsOffset:
    smb_write(e, 0x00, e->x);
    e->c = (uint8_t)0; // add contents of X to A to get
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // appropriate offset, then give back to X
    smb_set(e, &e->x, (uint8_t)e->a);

GetOffScreenBitsSet:
    smb_set(e, &e->a, (uint8_t)e->y); // save offscreen bits offset to stack for now
    smb_pha(e);
    smb_push_ret(e, 556); goto RunOffscrBitsSubs; Return_556:
    smb_shl(e, &e->a, 1); // move low nybble to high nybble
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_shl(e, &e->a, 1);
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // mask together with previously saved low nybble
    smb_write(e, 0x00, e->a); // store both here
    smb_pla(e); // get offscreen bits offset from stack
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00)); // get value here and store elsewhere
    smb_write(e, (SprObject_OffscrBits + e->y), e->a);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)ObjectOffset));
    goto Return;

//------------------------------------------------------------------------

RunOffscrBitsSubs:
    smb_push_ret(e, 557); goto GetXOffscreenBits; Return_557: // do subroutine here
    smb_shr(e, &e->a, 1); // move high nybble to low
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_write(e, 0x00, e->a); // store here
    goto GetYOffscreenBits;

GetXOffscreenBits:
    smb_write(e, 0x04, e->x); // save position in buffer to here
    smb_set(e, &e->y, (uint8_t)0x01); // start with right side of screen

XOfsLoop: // get pixel coordinate of edge
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ScreenEdge_X_Pos + e->y)));
    e->c = (uint8_t)1; // get difference between pixel coordinate of edge
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_X_Position + e->x))); // and pixel coordinate of object position
    smb_write(e, 0x07, e->a); // store here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(ScreenEdge_PageLoc + e->y))); // get page location of edge
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_PageLoc + e->x))); // subtract from page location of object position
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(DefaultXOnscreenOfs + e->y))); // load offset value here
    smb_compare(e, e->a, 0x00);
    if (e->n) goto XLdBData;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)((DefaultXOnscreenOfs + 1) + e->y))); // if not, load alternate offset value here
    smb_compare(e, e->a, 0x01);
    if ((!e->n)) goto XLdBData;
    smb_set(e, &e->a, (uint8_t)0x38); // if no branching, load value here and store
    smb_write(e, 0x06, e->a);
    smb_set(e, &e->a, (uint8_t)0x08); // load some other value and execute subroutine
    smb_push_ret(e, 558); goto DividePDiff; Return_558:

XLdBData: // get bits here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(XOffscreenBitsData + e->x)));
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x04)); // reobtain position in buffer
    smb_compare(e, e->a, 0x00); // if bits not zero, branch to leave
    if ((!e->z)) goto ExXOfsBS;
    smb_dec(e, &e->y); // otherwise, do left side of screen now
    if ((!e->n)) goto XOfsLoop;

ExXOfsBS:
    goto Return;

//------------------------------------------------------------------------

GetYOffscreenBits:
    smb_write(e, 0x04, e->x); // save position in buffer to here
    smb_set(e, &e->y, (uint8_t)0x01); // start with top of screen

YOfsLoop: // load coordinate for edge of vertical unit
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(HighPosUnitData + e->y)));
    e->c = (uint8_t)1;
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_Position + e->x))); // subtract from vertical coordinate of object
    smb_write(e, 0x07, e->a); // store here
    smb_set(e, &e->a, (uint8_t)0x01); // subtract one from vertical high byte of object
    smb_sub(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(SprObject_Y_HighPos + e->x)));
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(DefaultYOnscreenOfs + e->y))); // load offset value here
    smb_compare(e, e->a, 0x00);
    if (e->n) goto YLdBData;
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)((DefaultYOnscreenOfs + 1) + e->y))); // if not, load alternate offset value here
    smb_compare(e, e->a, 0x01);
    if ((!e->n)) goto YLdBData;
    smb_set(e, &e->a, (uint8_t)0x20); // if no branching, load value here and store
    smb_write(e, 0x06, e->a);
    smb_set(e, &e->a, (uint8_t)0x04); // load some other value and execute subroutine
    smb_push_ret(e, 559); goto DividePDiff; Return_559:

YLdBData: // get offscreen data bits using offset
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(YOffscreenBitsData + e->x)));
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)0x04)); // reobtain position in buffer
    smb_compare(e, e->a, 0x00);
    if ((!e->z)) goto ExYOfsBS;
    smb_dec(e, &e->y); // otherwise, do bottom of the screen now
    if ((!e->n)) goto YOfsLoop;

ExYOfsBS:
    goto Return;

//------------------------------------------------------------------------

DividePDiff:
    smb_write(e, 0x05, e->a); // store current value in A here
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x07)); // get pixel difference
    smb_compare(e, e->a, smb_read(e, (uint16_t)0x06)); // compare to preset value
    if (e->c) goto ExDivPD;
    smb_shr(e, &e->a, 1); // divide by eight
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1);
    smb_and(e, &e->a, (uint8_t)0x07); // mask out all but 3 LSB
    smb_compare(e, e->y, 0x01); // right side of the screen or top?
    if (e->c) goto SetOscrO;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x05)); // if not, add value to difference / 8

SetOscrO: // use as offset
    smb_set(e, &e->x, (uint8_t)e->a);

ExDivPD: // leave
    goto Return;

//------------------------------------------------------------------------

DrawSpriteObject:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x03)); // get saved flip control bits
    smb_shr(e, &e->a, 1);
    smb_shr(e, &e->a, 1); // move d1 into carry
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x00));
    if ((!e->c)) goto NoHFlip;
    smb_write(e, ((Sprite_Tilenumber + 4) + e->y), e->a); // store first tile into second sprite
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // and second into first sprite
    smb_write(e, (Sprite_Tilenumber + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)0x40); // activate horizontal flip OAM attribute
    if ((!e->z)) goto SetHFAt;

NoHFlip: // store first tile into first sprite
    smb_write(e, (Sprite_Tilenumber + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x01)); // and second into second sprite
    smb_write(e, ((Sprite_Tilenumber + 4) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)0x00); // clear bit for horizontal flip

SetHFAt: // add other OAM attributes if necessary
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x04));
    smb_write(e, (Sprite_Attributes + e->y), e->a); // store sprite attributes
    smb_write(e, ((Sprite_Attributes + 4) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // now the y coordinates
    smb_write(e, (Sprite_Y_Position + e->y), e->a); // note because they are
    smb_write(e, ((Sprite_Y_Position + 4) + e->y), e->a); // side by side, they are the same
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x05));
    smb_write(e, (Sprite_X_Position + e->y), e->a); // store x coordinate, then
    e->c = (uint8_t)0; // add 8 pixels and store another to
    smb_add(e, &e->a, (uint8_t)0x08); // put them side by side
    smb_write(e, ((Sprite_X_Position + 4) + e->y), e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0x02)); // add eight pixels to the next y
    e->c = (uint8_t)0; // coordinate
    smb_add(e, &e->a, (uint8_t)0x08);
    smb_write(e, 0x02, e->a);
    smb_set(e, &e->a, (uint8_t)e->y); // add eight to the offset in Y to
    e->c = (uint8_t)0; // move to the next two sprites
    smb_add(e, &e->a, (uint8_t)0x08);
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_inc(e, &e->x); // increment offset to return it to the
    smb_inc(e, &e->x); // routine that called this subroutine
    goto Return;

//------------------------------------------------------------------------

SoundEngine:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)OperMode)); // are we in title screen mode?
    if ((!e->z)) goto SndOn;
    smb_write(e, SND_MASTERCTRL_REG, e->a); // if so, disable sound and leave
    goto Return;

//------------------------------------------------------------------------

SndOn:
    smb_set(e, &e->a, (uint8_t)0xff);
    smb_write(e, JOYPAD_PORT2, e->a); // disable irqs and set frame counter mode???
    smb_set(e, &e->a, (uint8_t)0x0f);
    smb_write(e, SND_MASTERCTRL_REG, e->a); // enable first four channels
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PauseModeFlag)); // is sound already in pause mode?
    if ((!e->z)) goto InPause;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PauseSoundQueue)); // if not, check pause sfx queue
    smb_compare(e, e->a, 0x01);
    if ((!e->z)) goto RunSoundSubroutines;

InPause: // check pause sfx buffer
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PauseSoundBuffer));
    if ((!e->z)) goto ContPau;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PauseSoundQueue)); // check pause queue
    if (e->z) goto SkipSoundSubroutines;
    smb_write(e, PauseSoundBuffer, e->a); // if queue full, store in buffer and activate
    smb_write(e, PauseModeFlag, e->a); // pause mode to interrupt game sounds
    smb_set(e, &e->a, (uint8_t)0x00); // disable sound and clear sfx buffers
    smb_write(e, SND_MASTERCTRL_REG, e->a);
    smb_write(e, Square1SoundBuffer, e->a);
    smb_write(e, Square2SoundBuffer, e->a);
    smb_write(e, NoiseSoundBuffer, e->a);
    smb_set(e, &e->a, (uint8_t)0x0f);
    smb_write(e, SND_MASTERCTRL_REG, e->a); // enable sound again
    smb_set(e, &e->a, (uint8_t)0x2a); // store length of sound in pause counter
    smb_write(e, Squ1_SfxLenCounter, e->a);

PTone1F: // play first tone
    smb_set(e, &e->a, (uint8_t)0x44);
    if ((!e->z)) goto PTRegC;

ContPau: // check pause length left
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Squ1_SfxLenCounter));
    smb_compare(e, e->a, 0x24); // time to play second?
    if (e->z) goto PTone2F;
    smb_compare(e, e->a, 0x1e); // time to play first again?
    if (e->z) goto PTone1F;
    smb_compare(e, e->a, 0x18); // time to play second again?
    if ((!e->z)) goto DecPauC;

PTone2F: // store reg contents and play the pause sfx
    smb_set(e, &e->a, (uint8_t)0x64);

PTRegC:
    smb_set(e, &e->x, (uint8_t)0x84);
    smb_set(e, &e->y, (uint8_t)0x7f);
    smb_push_ret(e, 560); goto PlaySqu1Sfx; Return_560:

DecPauC: // decrement pause sfx counter
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Squ1_SfxLenCounter, &tmp); smb_dec(e, p_tmp); }
    if ((!e->z)) goto SkipSoundSubroutines;
    smb_set(e, &e->a, (uint8_t)0x00); // disable sound if in pause mode and
    smb_write(e, SND_MASTERCTRL_REG, e->a); // not currently playing the pause sfx
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)PauseSoundBuffer)); // if no longer playing pause sfx, check to see
    smb_compare(e, e->a, 0x02); // if we need to be playing sound again
    if ((!e->z)) goto SkipPIn;
    smb_set(e, &e->a, (uint8_t)0x00); // clear pause mode to allow game sounds again
    smb_write(e, PauseModeFlag, e->a);

SkipPIn: // clear pause sfx buffer
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, PauseSoundBuffer, e->a);
    if (e->z) goto SkipSoundSubroutines;

RunSoundSubroutines:
    smb_push_ret(e, 561); goto Square1SfxHandler; Return_561: // play sfx on square channel 1
    smb_push_ret(e, 562); goto Square2SfxHandler; Return_562: //  ''  ''  '' square channel 2
    smb_push_ret(e, 563); goto NoiseSfxHandler; Return_563: //  ''  ''  '' noise channel
    smb_push_ret(e, 564); goto MusicHandler; Return_564: // play music on all channels
    smb_set(e, &e->a, (uint8_t)0x00); // clear the music queues
    smb_write(e, AreaMusicQueue, e->a);
    smb_write(e, EventMusicQueue, e->a);

SkipSoundSubroutines:
    smb_set(e, &e->a, (uint8_t)0x00); // clear the sound effects queues
    smb_write(e, Square1SoundQueue, e->a);
    smb_write(e, Square2SoundQueue, e->a);
    smb_write(e, NoiseSoundQueue, e->a);
    smb_write(e, PauseSoundQueue, e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)DAC_Counter)); // load some sort of counter
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaMusicBuffer));
    smb_and(e, &e->a, (uint8_t)0b00000011); // check for specific music
    if (e->z) goto NoIncDAC;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)DAC_Counter, &tmp); smb_inc(e, p_tmp); } // increment and check counter
    smb_compare(e, e->y, 0x30);
    if ((!e->c)) goto StrWave;

NoIncDAC:
    smb_set(e, &e->a, (uint8_t)e->y);
    if (e->z) goto StrWave;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)DAC_Counter, &tmp); smb_dec(e, p_tmp); } // decrement counter

StrWave: // store into DMC load register (??)
    smb_write(e, (SND_DELTA_REG + 1), e->y);
    goto Return; // we are done here

//------------------------------------------------------------------------

Dump_Squ1_Regs:
    smb_write(e, (SND_SQUARE1_REG + 1), e->y); // dump the contents of X and Y into square 1's control regs
    smb_write(e, SND_SQUARE1_REG, e->x);
    goto Return;

//------------------------------------------------------------------------

PlaySqu1Sfx:
    smb_push_ret(e, 565); goto Dump_Squ1_Regs; Return_565: // do sub to set ctrl regs for square 1, then set frequency regs

SetFreq_Squ1:
    smb_set(e, &e->x, (uint8_t)0x00); // set frequency reg offset for square 1 sound channel

Dump_Freq_Regs:
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((FreqRegLookupTbl + 1) + e->y))); // use previous contents of A for sound reg offset
    if (e->z) goto NoTone;
    smb_write(e, ((SND_REGISTER + 2) + e->x), e->a); // first byte goes into LSB of frequency divider
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(FreqRegLookupTbl + e->y))); // second byte goes into 3 MSB plus extra bit for
    smb_or(e, &e->a, (uint8_t)0b00001000); // length counter
    smb_write(e, ((SND_REGISTER + 3) + e->x), e->a);

NoTone:
    goto Return;

//------------------------------------------------------------------------

Dump_Sq2_Regs:
    smb_write(e, SND_SQUARE2_REG, e->x); // dump the contents of X and Y into square 2's control regs
    smb_write(e, (SND_SQUARE2_REG + 1), e->y);
    goto Return;

//------------------------------------------------------------------------

PlaySqu2Sfx:
    smb_push_ret(e, 566); goto Dump_Sq2_Regs; Return_566: // do sub to set ctrl regs for square 2, then set frequency regs

SetFreq_Squ2:
    smb_set(e, &e->x, (uint8_t)0x04); // set frequency reg offset for square 2 sound channel
    if ((!e->z)) goto Dump_Freq_Regs;

SetFreq_Tri:
    smb_set(e, &e->x, (uint8_t)0x08); // set frequency reg offset for triangle sound channel
    if ((!e->z)) goto Dump_Freq_Regs;

PlayFlagpoleSlide:
    smb_set(e, &e->a, (uint8_t)0x40); // store length of flagpole sound
    smb_write(e, Squ1_SfxLenCounter, e->a);
    smb_set(e, &e->a, (uint8_t)0x62); // load part of reg contents for flagpole sound
    smb_push_ret(e, 567); goto SetFreq_Squ1; Return_567:
    smb_set(e, &e->x, (uint8_t)0x99); // now load the rest
    if ((!e->z)) goto FPS2nd;

PlaySmallJump:
    smb_set(e, &e->a, (uint8_t)0x26); // branch here for small mario jumping sound
    if ((!e->z)) goto JumpRegContents;

PlayBigJump:
    smb_set(e, &e->a, (uint8_t)0x18); // branch here for big mario jumping sound

JumpRegContents:
    smb_set(e, &e->x, (uint8_t)0x82); // note that small and big jump borrow each others' reg contents
    smb_set(e, &e->y, (uint8_t)0xa7); // anyway, this loads the first part of mario's jumping sound
    smb_push_ret(e, 568); goto PlaySqu1Sfx; Return_568:
    smb_set(e, &e->a, (uint8_t)0x28); // store length of sfx for both jumping sounds
    smb_write(e, Squ1_SfxLenCounter, e->a); // then continue on here

ContinueSndJump:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Squ1_SfxLenCounter)); // jumping sounds seem to be composed of three parts
    smb_compare(e, e->a, 0x25); // check for time to play second part yet
    if ((!e->z)) goto N2Prt;
    smb_set(e, &e->x, (uint8_t)0x5f); // load second part
    smb_set(e, &e->y, (uint8_t)0xf6);
    if ((!e->z)) goto DmpJpFPS;

N2Prt: // check for third part
    smb_compare(e, e->a, 0x20);
    if ((!e->z)) goto DecJpFPS;
    smb_set(e, &e->x, (uint8_t)0x48); // load third part

FPS2nd: // the flagpole slide sound shares part of third part
    smb_set(e, &e->y, (uint8_t)0xbc);

DmpJpFPS:
    smb_push_ret(e, 569); goto Dump_Squ1_Regs; Return_569:
    if ((!e->z)) goto DecJpFPS;

PlayFireballThrow:
    smb_set(e, &e->a, (uint8_t)0x05);
    smb_set(e, &e->y, (uint8_t)0x99); // load reg contents for fireball throw sound
    if ((!e->z)) goto Fthrow;

PlayBump:
    smb_set(e, &e->a, (uint8_t)0x0a); // load length of sfx and reg contents for bump sound
    smb_set(e, &e->y, (uint8_t)0x93);

Fthrow: // the fireball sound shares reg contents with the bump sound
    smb_set(e, &e->x, (uint8_t)0x9e);
    smb_write(e, Squ1_SfxLenCounter, e->a);
    smb_set(e, &e->a, (uint8_t)0x0c); // load offset for bump sound
    smb_push_ret(e, 570); goto PlaySqu1Sfx; Return_570:

ContinueBumpThrow:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Squ1_SfxLenCounter)); // check for second part of bump sound
    smb_compare(e, e->a, 0x06);
    if ((!e->z)) goto DecJpFPS;
    smb_set(e, &e->a, (uint8_t)0xbb); // load second part directly
    smb_write(e, (SND_SQUARE1_REG + 1), e->a);

DecJpFPS: // unconditional branch
    if ((!e->z)) goto BranchToDecLength1;

Square1SfxHandler:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Square1SoundQueue)); // check for sfx in queue
    if (e->z) goto CheckSfx1Buffer;
    smb_write(e, Square1SoundBuffer, e->y); // if found, put in buffer
    if (e->n) goto PlaySmallJump;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square1SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayBigJump;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square1SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayBump;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square1SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlaySwimStomp;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square1SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlaySmackEnemy;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square1SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayPipeDownInj;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square1SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayFireballThrow;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square1SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayFlagpoleSlide;

CheckSfx1Buffer:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Square1SoundBuffer)); // check for sfx in buffer
    if (e->z) goto ExS1H;
    if (e->n) goto ContinueSndJump;
    smb_shr(e, &e->a, 1);
    if (e->c) goto ContinueSndJump;
    smb_shr(e, &e->a, 1);
    if (e->c) goto ContinueBumpThrow;
    smb_shr(e, &e->a, 1);
    if (e->c) goto ContinueSwimStomp;
    smb_shr(e, &e->a, 1);
    if (e->c) goto ContinueSmackEnemy;
    smb_shr(e, &e->a, 1);
    if (e->c) goto ContinuePipeDownInj;
    smb_shr(e, &e->a, 1);
    if (e->c) goto ContinueBumpThrow;
    smb_shr(e, &e->a, 1);
    if (e->c) goto DecrementSfx1Length;

ExS1H:
    goto Return;

//------------------------------------------------------------------------

PlaySwimStomp:
    smb_set(e, &e->a, (uint8_t)0x0e); // store length of swim/stomp sound
    smb_write(e, Squ1_SfxLenCounter, e->a);
    smb_set(e, &e->y, (uint8_t)0x9c); // store reg contents for swim/stomp sound
    smb_set(e, &e->x, (uint8_t)0x9e);
    smb_set(e, &e->a, (uint8_t)0x26);
    smb_push_ret(e, 571); goto PlaySqu1Sfx; Return_571:

ContinueSwimStomp:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Squ1_SfxLenCounter)); // look up reg contents in data section based on
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((SwimStompEnvelopeData - 1) + e->y))); // length of sound left, used to control sound's
    smb_write(e, SND_SQUARE1_REG, e->a); // envelope
    smb_compare(e, e->y, 0x06);
    if ((!e->z)) goto BranchToDecLength1;
    smb_set(e, &e->a, (uint8_t)0x9e); // when the length counts down to a certain point, put this
    smb_write(e, (SND_SQUARE1_REG + 2), e->a); // directly into the LSB of square 1's frequency divider

BranchToDecLength1:
    if ((!e->z)) goto DecrementSfx1Length;

PlaySmackEnemy:
    smb_set(e, &e->a, (uint8_t)0x0e); // store length of smack enemy sound
    smb_set(e, &e->y, (uint8_t)0xcb);
    smb_set(e, &e->x, (uint8_t)0x9f);
    smb_write(e, Squ1_SfxLenCounter, e->a);
    smb_set(e, &e->a, (uint8_t)0x28); // store reg contents for smack enemy sound
    smb_push_ret(e, 572); goto PlaySqu1Sfx; Return_572:
    if ((!e->z)) goto DecrementSfx1Length;

ContinueSmackEnemy:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Squ1_SfxLenCounter)); // check about halfway through
    smb_compare(e, e->y, 0x08);
    if ((!e->z)) goto SmSpc;
    smb_set(e, &e->a, (uint8_t)0xa0); // if we're at the about-halfway point, make the second tone
    smb_write(e, (SND_SQUARE1_REG + 2), e->a); // in the smack enemy sound
    smb_set(e, &e->a, (uint8_t)0x9f);
    if ((!e->z)) goto SmTick;

SmSpc: // this creates spaces in the sound, giving it its distinct noise
    smb_set(e, &e->a, (uint8_t)0x90);

SmTick:
    smb_write(e, SND_SQUARE1_REG, e->a);

DecrementSfx1Length:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Squ1_SfxLenCounter, &tmp); smb_dec(e, p_tmp); } // decrement length of sfx
    if ((!e->z)) goto ExSfx1;

StopSquare1Sfx:
    smb_set(e, &e->x, (uint8_t)0x00); // if end of sfx reached, clear buffer
    smb_write(e, 0xf1, e->x); // and stop making the sfx
    smb_set(e, &e->x, (uint8_t)0x0e);
    smb_write(e, SND_MASTERCTRL_REG, e->x);
    smb_set(e, &e->x, (uint8_t)0x0f);
    smb_write(e, SND_MASTERCTRL_REG, e->x);

ExSfx1:
    goto Return;

//------------------------------------------------------------------------

PlayPipeDownInj:
    smb_set(e, &e->a, (uint8_t)0x2f); // load length of pipedown sound
    smb_write(e, Squ1_SfxLenCounter, e->a);

ContinuePipeDownInj:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Squ1_SfxLenCounter)); // some bitwise logic, forces the regs
    smb_shr(e, &e->a, 1); // to be written to only during six specific times
    if (e->c) goto NoPDwnL;
    smb_shr(e, &e->a, 1);
    if (e->c) goto NoPDwnL;
    smb_and(e, &e->a, (uint8_t)0b00000010);
    if (e->z) goto NoPDwnL;
    smb_set(e, &e->y, (uint8_t)0x91); // and this is where it actually gets written in
    smb_set(e, &e->x, (uint8_t)0x9a);
    smb_set(e, &e->a, (uint8_t)0x44);
    smb_push_ret(e, 573); goto PlaySqu1Sfx; Return_573:

NoPDwnL:
    goto DecrementSfx1Length;

PlayCoinGrab:
    smb_set(e, &e->a, (uint8_t)0x35); // load length of coin grab sound
    smb_set(e, &e->x, (uint8_t)0x8d); // and part of reg contents
    if ((!e->z)) goto CGrab_TTickRegL;

PlayTimerTick:
    smb_set(e, &e->a, (uint8_t)0x06); // load length of timer tick sound
    smb_set(e, &e->x, (uint8_t)0x98); // and part of reg contents

CGrab_TTickRegL:
    smb_write(e, Squ2_SfxLenCounter, e->a);
    smb_set(e, &e->y, (uint8_t)0x7f); // load the rest of reg contents
    smb_set(e, &e->a, (uint8_t)0x42); // of coin grab and timer tick sound
    smb_push_ret(e, 574); goto PlaySqu2Sfx; Return_574:

ContinueCGrabTTick:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Squ2_SfxLenCounter)); // check for time to play second tone yet
    smb_compare(e, e->a, 0x30); // timer tick sound also executes this, not sure why
    if ((!e->z)) goto N2Tone;
    smb_set(e, &e->a, (uint8_t)0x54); // if so, load the tone directly into the reg
    smb_write(e, (SND_SQUARE2_REG + 2), e->a);

N2Tone:
    if ((!e->z)) goto DecrementSfx2Length;

PlayBlast:
    smb_set(e, &e->a, (uint8_t)0x20); // load length of fireworks/gunfire sound
    smb_write(e, Squ2_SfxLenCounter, e->a);
    smb_set(e, &e->y, (uint8_t)0x94); // load reg contents of fireworks/gunfire sound
    smb_set(e, &e->a, (uint8_t)0x5e);
    if ((!e->z)) goto SBlasJ;

ContinueBlast:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Squ2_SfxLenCounter)); // check for time to play second part
    smb_compare(e, e->a, 0x18);
    if ((!e->z)) goto DecrementSfx2Length;
    smb_set(e, &e->y, (uint8_t)0x93); // load second part reg contents then
    smb_set(e, &e->a, (uint8_t)0x18);

SBlasJ: // unconditional branch to load rest of reg contents
    if ((!e->z)) goto BlstSJp;

PlayPowerUpGrab:
    smb_set(e, &e->a, (uint8_t)0x36); // load length of power-up grab sound
    smb_write(e, Squ2_SfxLenCounter, e->a);

ContinuePowerUpGrab:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Squ2_SfxLenCounter)); // load frequency reg based on length left over
    smb_shr(e, &e->a, 1); // divide by 2
    if (e->c) goto DecrementSfx2Length;
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((PowerUpGrabFreqData - 1) + e->y))); // use length left over / 2 for frequency offset
    smb_set(e, &e->x, (uint8_t)0x5d); // store reg contents of power-up grab sound
    smb_set(e, &e->y, (uint8_t)0x7f);

LoadSqu2Regs:
    smb_push_ret(e, 575); goto PlaySqu2Sfx; Return_575:

DecrementSfx2Length:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Squ2_SfxLenCounter, &tmp); smb_dec(e, p_tmp); } // decrement length of sfx
    if ((!e->z)) goto ExSfx2;

EmptySfx2Buffer:
    smb_set(e, &e->x, (uint8_t)0x00); // initialize square 2's sound effects buffer
    smb_write(e, Square2SoundBuffer, e->x);

StopSquare2Sfx:
    smb_set(e, &e->x, (uint8_t)0x0d); // stop playing the sfx
    smb_write(e, SND_MASTERCTRL_REG, e->x);
    smb_set(e, &e->x, (uint8_t)0x0f);
    smb_write(e, SND_MASTERCTRL_REG, e->x);

ExSfx2:
    goto Return;

//------------------------------------------------------------------------

Square2SfxHandler:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Square2SoundBuffer)); // special handling for the 1-up sound to keep it
    smb_and(e, &e->a, (uint8_t)Sfx_ExtraLife); // from being interrupted by other sounds on square 2
    if ((!e->z)) goto ContinueExtraLife;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Square2SoundQueue)); // check for sfx in queue
    if (e->z) goto CheckSfx2Buffer;
    smb_write(e, Square2SoundBuffer, e->y); // if found, put in buffer and check for the following
    if (e->n) goto PlayBowserFall;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square2SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayCoinGrab;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square2SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayGrowPowerUp;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square2SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayGrowVine;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square2SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayBlast;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square2SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayTimerTick;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square2SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayPowerUpGrab;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Square2SoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayExtraLife;

CheckSfx2Buffer:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Square2SoundBuffer)); // check for sfx in buffer
    if (e->z) goto ExS2H;
    if (e->n) goto ContinueBowserFall;
    smb_shr(e, &e->a, 1);
    if (e->c) goto Cont_CGrab_TTick;
    smb_shr(e, &e->a, 1);
    if (e->c) goto ContinueGrowItems;
    smb_shr(e, &e->a, 1);
    if (e->c) goto ContinueGrowItems;
    smb_shr(e, &e->a, 1);
    if (e->c) goto ContinueBlast;
    smb_shr(e, &e->a, 1);
    if (e->c) goto Cont_CGrab_TTick;
    smb_shr(e, &e->a, 1);
    if (e->c) goto ContinuePowerUpGrab;
    smb_shr(e, &e->a, 1);
    if (e->c) goto ContinueExtraLife;

ExS2H:
    goto Return;

//------------------------------------------------------------------------

Cont_CGrab_TTick:
    goto ContinueCGrabTTick;

JumpToDecLength2:
    goto DecrementSfx2Length;

PlayBowserFall:
    smb_set(e, &e->a, (uint8_t)0x38); // load length of bowser defeat sound
    smb_write(e, Squ2_SfxLenCounter, e->a);
    smb_set(e, &e->y, (uint8_t)0xc4); // load contents of reg for bowser defeat sound
    smb_set(e, &e->a, (uint8_t)0x18);

BlstSJp:
    if ((!e->z)) goto PBFRegs;

ContinueBowserFall:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Squ2_SfxLenCounter)); // check for almost near the end
    smb_compare(e, e->a, 0x08);
    if ((!e->z)) goto DecrementSfx2Length;
    smb_set(e, &e->y, (uint8_t)0xa4); // if so, load the rest of reg contents for bowser defeat sound
    smb_set(e, &e->a, (uint8_t)0x5a);

PBFRegs: // the fireworks/gunfire sound shares part of reg contents here
    smb_set(e, &e->x, (uint8_t)0x9f);

EL_LRegs: // this is an unconditional branch outta here
    if ((!e->z)) goto LoadSqu2Regs;

PlayExtraLife:
    smb_set(e, &e->a, (uint8_t)0x30); // load length of 1-up sound
    smb_write(e, Squ2_SfxLenCounter, e->a);

ContinueExtraLife:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Squ2_SfxLenCounter));
    smb_set(e, &e->x, (uint8_t)0x03); // load new tones only every eight frames

DivLLoop:
    smb_shr(e, &e->a, 1);
    if (e->c) goto JumpToDecLength2;
    smb_dec(e, &e->x);
    if ((!e->z)) goto DivLLoop;
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((ExtraLifeFreqData - 1) + e->y))); // load our reg contents
    smb_set(e, &e->x, (uint8_t)0x82);
    smb_set(e, &e->y, (uint8_t)0x7f);
    if ((!e->z)) goto EL_LRegs;

PlayGrowPowerUp:
    smb_set(e, &e->a, (uint8_t)0x10); // load length of power-up reveal sound
    if ((!e->z)) goto GrowItemRegs;

PlayGrowVine:
    smb_set(e, &e->a, (uint8_t)0x20); // load length of vine grow sound

GrowItemRegs:
    smb_write(e, Squ2_SfxLenCounter, e->a);
    smb_set(e, &e->a, (uint8_t)0x7f); // load contents of reg for both sounds directly
    smb_write(e, (SND_SQUARE2_REG + 1), e->a);
    smb_set(e, &e->a, (uint8_t)0x00); // start secondary counter for both sounds
    smb_write(e, Sfx_SecondaryCounter, e->a);

ContinueGrowItems:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Sfx_SecondaryCounter, &tmp); smb_inc(e, p_tmp); } // increment secondary counter for both sounds
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Sfx_SecondaryCounter)); // this sound doesn't decrement the usual counter
    smb_shr(e, &e->a, 1); // divide by 2 to get the offset
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_compare(e, e->y, smb_read(e, (uint16_t)Squ2_SfxLenCounter)); // have we reached the end yet?
    if (e->z) goto StopGrowItems;
    smb_set(e, &e->a, (uint8_t)0x9d); // load contents of other reg directly
    smb_write(e, SND_SQUARE2_REG, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(PUp_VGrow_FreqData + e->y))); // use secondary counter / 2 as offset for frequency regs
    smb_push_ret(e, 576); goto SetFreq_Squ2; Return_576:
    goto Return;

//------------------------------------------------------------------------

StopGrowItems:
    goto EmptySfx2Buffer; // branch to stop playing sounds

PlayBrickShatter:
    smb_set(e, &e->a, (uint8_t)0x20); // load length of brick shatter sound
    smb_write(e, Noise_SfxLenCounter, e->a);

ContinueBrickShatter:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Noise_SfxLenCounter));
    smb_shr(e, &e->a, 1); // divide by 2 and check for bit set to use offset
    if ((!e->c)) goto DecrementSfx3Length;
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)(BrickShatterFreqData + e->y))); // load reg contents of brick shatter sound
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(BrickShatterEnvData + e->y)));

PlayNoiseSfx:
    smb_write(e, SND_NOISE_REG, e->a); // play the sfx
    smb_write(e, (SND_NOISE_REG + 2), e->x);
    smb_set(e, &e->a, (uint8_t)0x18);
    smb_write(e, (SND_NOISE_REG + 3), e->a);

DecrementSfx3Length:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Noise_SfxLenCounter, &tmp); smb_dec(e, p_tmp); } // decrement length of sfx
    if ((!e->z)) goto ExSfx3;
    smb_set(e, &e->a, (uint8_t)0xf0); // if done, stop playing the sfx
    smb_write(e, SND_NOISE_REG, e->a);
    smb_set(e, &e->a, (uint8_t)0x00);
    smb_write(e, NoiseSoundBuffer, e->a);

ExSfx3:
    goto Return;

//------------------------------------------------------------------------

NoiseSfxHandler:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)NoiseSoundQueue)); // check for sfx in queue
    if (e->z) goto CheckNoiseBuffer;
    smb_write(e, NoiseSoundBuffer, e->y); // if found, put in buffer
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)NoiseSoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayBrickShatter;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)NoiseSoundQueue, &tmp); smb_shr(e, p_tmp, 1); }
    if (e->c) goto PlayBowserFlame;

CheckNoiseBuffer:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)NoiseSoundBuffer)); // check for sfx in buffer
    if (e->z) goto ExNH;
    smb_shr(e, &e->a, 1);
    if (e->c) goto ContinueBrickShatter;
    smb_shr(e, &e->a, 1);
    if (e->c) goto ContinueBowserFlame;

ExNH:
    goto Return;

//------------------------------------------------------------------------

PlayBowserFlame:
    smb_set(e, &e->a, (uint8_t)0x40); // load length of bowser flame sound
    smb_write(e, Noise_SfxLenCounter, e->a);

ContinueBowserFlame:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Noise_SfxLenCounter));
    smb_shr(e, &e->a, 1);
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->x, (uint8_t)0x0f); // load reg contents of bowser flame sound
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((BowserFlameEnvData - 1) + e->y)));
    if ((!e->z)) goto PlayNoiseSfx;

ContinueMusic:
    goto HandleSquare2Music; // if we have music, start with square 2 channel

MusicHandler:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EventMusicQueue)); // check event music queue
    if ((!e->z)) goto LoadEventMusic;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaMusicQueue)); // check area music queue
    if ((!e->z)) goto LoadAreaMusic;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EventMusicBuffer)); // check both buffers
    smb_or(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaMusicBuffer));
    if ((!e->z)) goto ContinueMusic;
    goto Return; // no music, then leave

//------------------------------------------------------------------------

LoadEventMusic:
    smb_write(e, EventMusicBuffer, e->a); // copy event music queue contents to buffer
    smb_compare(e, e->a, DeathMusic); // is it death music?
    if ((!e->z)) goto NoStopSfx;
    smb_push_ret(e, 577); goto StopSquare1Sfx; Return_577: // stop sfx in square 1 and 2
    smb_push_ret(e, 578); goto StopSquare2Sfx; Return_578: // but clear only square 1's sfx buffer

NoStopSfx:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)AreaMusicBuffer));
    smb_write(e, AreaMusicBuffer_Alt, e->x); // save current area music buffer to be re-obtained later
    smb_set(e, &e->y, (uint8_t)0x00);
    smb_write(e, NoteLengthTblAdder, e->y); // default value for additional length byte offset
    smb_write(e, AreaMusicBuffer, e->y); // clear area music buffer
    smb_compare(e, e->a, TimeRunningOutMusic); // is it time running out music?
    if ((!e->z)) goto FindEventMusicHeader;
    smb_set(e, &e->x, (uint8_t)0x08); // load offset to be added to length byte of header
    smb_write(e, NoteLengthTblAdder, e->x);
    if ((!e->z)) goto FindEventMusicHeader;

LoadAreaMusic:
    smb_compare(e, e->a, 0x04); // is it underground music?
    if ((!e->z)) goto NoStop1;
    smb_push_ret(e, 579); goto StopSquare1Sfx; Return_579:

NoStop1: // start counter used only by ground level music
    smb_set(e, &e->y, (uint8_t)0x10);

GMLoopB:
    smb_write(e, GroundMusicHeaderOfs, e->y);

HandleAreaMusicLoopB:
    smb_set(e, &e->y, (uint8_t)0x00); // clear event music buffer
    smb_write(e, EventMusicBuffer, e->y);
    smb_write(e, AreaMusicBuffer, e->a); // copy area music queue contents to buffer
    smb_compare(e, e->a, 0x01); // is it ground level music?
    if ((!e->z)) goto FindAreaMusicHeader;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)GroundMusicHeaderOfs, &tmp); smb_inc(e, p_tmp); } // increment but only if playing ground level music
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)GroundMusicHeaderOfs)); // is it time to loopback ground level music?
    smb_compare(e, e->y, 0x32);
    if ((!e->z)) goto LoadHeader;
    smb_set(e, &e->y, (uint8_t)0x11);
    if ((!e->z)) goto GMLoopB;

FindAreaMusicHeader:
    smb_set(e, &e->y, (uint8_t)0x08); // load Y for offset of area music
    smb_write(e, MusicOffset_Square2, e->y); // residual instruction here

FindEventMusicHeader:
    smb_inc(e, &e->y); // increment Y pointer based on previously loaded queue contents
    smb_shr(e, &e->a, 1); // bit shift and increment until we find a set bit for music
    if ((!e->c)) goto FindEventMusicHeader;

LoadHeader:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MusicHeaderOffsetData + e->y))); // load offset for header
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MusicHeaderData + e->y))); // now load the header
    smb_write(e, NoteLenLookupTblOfs, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((MusicHeaderData + 1) + e->y)));
    smb_write(e, MusicDataLow, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((MusicHeaderData + 2) + e->y)));
    smb_write(e, MusicDataHigh, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((MusicHeaderData + 3) + e->y)));
    smb_write(e, MusicOffset_Triangle, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((MusicHeaderData + 4) + e->y)));
    smb_write(e, MusicOffset_Square1, e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)((MusicHeaderData + 5) + e->y)));
    smb_write(e, MusicOffset_Noise, e->a);
    smb_write(e, NoiseDataLoopbackOfs, e->a);
    smb_set(e, &e->a, (uint8_t)0x01); // initialize music note counters
    smb_write(e, Squ2_NoteLenCounter, e->a);
    smb_write(e, Squ1_NoteLenCounter, e->a);
    smb_write(e, Tri_NoteLenCounter, e->a);
    smb_write(e, Noise_BeatLenCounter, e->a);
    smb_set(e, &e->a, (uint8_t)0x00); // initialize music data offset for square 2
    smb_write(e, MusicOffset_Square2, e->a);
    smb_write(e, AltRegContentFlag, e->a); // initialize alternate control reg data used by square 1
    smb_set(e, &e->a, (uint8_t)0x0b); // disable triangle channel and reenable it
    smb_write(e, SND_MASTERCTRL_REG, e->a);
    smb_set(e, &e->a, (uint8_t)0x0f);
    smb_write(e, SND_MASTERCTRL_REG, e->a);

HandleSquare2Music:
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Squ2_NoteLenCounter, &tmp); smb_dec(e, p_tmp); } // decrement square 2 note length
    if ((!e->z)) goto MiscSqu2MusicTasks;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)MusicOffset_Square2)); // increment square 2 music offset and fetch data
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)MusicOffset_Square2, &tmp); smb_inc(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)MusicData) + e->y)));
    if (e->z) goto EndOfMusicData;
    if ((!e->n)) goto Squ2NoteHandler;
    if ((!e->z)) goto Squ2LengthHandler;

EndOfMusicData:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EventMusicBuffer)); // check secondary buffer for time running out music
    smb_compare(e, e->a, TimeRunningOutMusic);
    if ((!e->z)) goto NotTRO;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaMusicBuffer_Alt)); // load previously saved contents of primary buffer
    if ((!e->z)) goto MusicLoopBack;

NotTRO: // check for victory music (the only secondary that loops)
    smb_and(e, &e->a, (uint8_t)VictoryMusic);
    if ((!e->z)) goto VictoryMLoopBack;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaMusicBuffer)); // check primary buffer for any music except pipe intro
    smb_and(e, &e->a, (uint8_t)0b01011111);
    if ((!e->z)) goto MusicLoopBack;
    smb_set(e, &e->a, (uint8_t)0x00); // clear primary and secondary buffers and initialize
    smb_write(e, AreaMusicBuffer, e->a); // control regs of square and triangle channels
    smb_write(e, EventMusicBuffer, e->a);
    smb_write(e, SND_TRIANGLE_REG, e->a);
    smb_set(e, &e->a, (uint8_t)0x90);
    smb_write(e, SND_SQUARE1_REG, e->a);
    smb_write(e, SND_SQUARE2_REG, e->a);
    goto Return;

//------------------------------------------------------------------------

MusicLoopBack:
    goto HandleAreaMusicLoopB;

VictoryMLoopBack:
    goto LoadEventMusic;

Squ2LengthHandler:
    smb_push_ret(e, 580); goto ProcessLengthData; Return_580: // store length of note
    smb_write(e, Squ2_NoteLenBuffer, e->a);
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)MusicOffset_Square2)); // fetch another byte (MUST NOT BE LENGTH BYTE!)
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)MusicOffset_Square2, &tmp); smb_inc(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)MusicData) + e->y)));

Squ2NoteHandler:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)Square2SoundBuffer)); // is there a sound playing on this channel?
    if ((!e->z)) goto SkipFqL1;
    smb_push_ret(e, 581); goto SetFreq_Squ2; Return_581: // no, then play the note
    if (e->z) goto Rest;
    smb_push_ret(e, 582); goto LoadControlRegs; Return_582: // if not, load control regs for square 2

Rest: // save contents of A
    smb_write(e, Squ2_EnvelopeDataCtrl, e->a);
    smb_push_ret(e, 583); goto Dump_Sq2_Regs; Return_583: // dump X and Y into square 2 control regs

SkipFqL1: // save length in square 2 note counter
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Squ2_NoteLenBuffer));
    smb_write(e, Squ2_NoteLenCounter, e->a);

MiscSqu2MusicTasks:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Square2SoundBuffer)); // is there a sound playing on square 2?
    if ((!e->z)) goto HandleSquare1Music;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EventMusicBuffer)); // check for death music or d4 set on secondary buffer
    smb_and(e, &e->a, (uint8_t)0b10010001); // note that regs for death music or d4 are loaded by default
    if ((!e->z)) goto HandleSquare1Music;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Squ2_EnvelopeDataCtrl)); // check for contents saved from LoadControlRegs
    if (e->z) goto NoDecEnv1;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Squ2_EnvelopeDataCtrl, &tmp); smb_dec(e, p_tmp); } // decrement unless already zero

NoDecEnv1: // do a load of envelope data to replace default
    smb_push_ret(e, 584); goto LoadEnvelopeData; Return_584:
    smb_write(e, SND_SQUARE2_REG, e->a); // based on offset set by first load unless playing
    smb_set(e, &e->x, (uint8_t)0x7f); // death music or d4 set on secondary buffer
    smb_write(e, (SND_SQUARE2_REG + 1), e->x);

HandleSquare1Music:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)MusicOffset_Square1)); // is there a nonzero offset here?
    if (e->z) goto HandleTriangleMusic;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Squ1_NoteLenCounter, &tmp); smb_dec(e, p_tmp); } // decrement square 1 note length
    if ((!e->z)) goto MiscSqu1MusicTasks;

FetchSqu1MusicData:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)MusicOffset_Square1)); // increment square 1 music offset and fetch data
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)MusicOffset_Square1, &tmp); smb_inc(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)MusicData) + e->y)));
    if ((!e->z)) goto Squ1NoteHandler;
    smb_set(e, &e->a, (uint8_t)0x83);
    smb_write(e, SND_SQUARE1_REG, e->a); // store some data into control regs for square 1
    smb_set(e, &e->a, (uint8_t)0x94); // and fetch another byte of data, used to give
    smb_write(e, (SND_SQUARE1_REG + 1), e->a); // death music its unique sound
    smb_write(e, AltRegContentFlag, e->a);
    if ((!e->z)) goto FetchSqu1MusicData;

Squ1NoteHandler:
    smb_push_ret(e, 585); goto AlternateLengthHandler; Return_585:
    smb_write(e, Squ1_NoteLenCounter, e->a); // save contents of A in square 1 note counter
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Square1SoundBuffer)); // is there a sound playing on square 1?
    if ((!e->z)) goto HandleTriangleMusic;
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_and(e, &e->a, (uint8_t)0b00111110); // change saved data to appropriate note format
    smb_push_ret(e, 586); goto SetFreq_Squ1; Return_586: // play the note
    if (e->z) goto SkipCtrlL;
    smb_push_ret(e, 587); goto LoadControlRegs; Return_587:

SkipCtrlL: // save envelope offset
    smb_write(e, Squ1_EnvelopeDataCtrl, e->a);
    smb_push_ret(e, 588); goto Dump_Squ1_Regs; Return_588:

MiscSqu1MusicTasks:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)Square1SoundBuffer)); // is there a sound playing on square 1?
    if ((!e->z)) goto HandleTriangleMusic;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EventMusicBuffer)); // check for death music or d4 set on secondary buffer
    smb_and(e, &e->a, (uint8_t)0b10010001);
    if ((!e->z)) goto DeathMAltReg;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)Squ1_EnvelopeDataCtrl)); // check saved envelope offset
    if (e->z) goto NoDecEnv2;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Squ1_EnvelopeDataCtrl, &tmp); smb_dec(e, p_tmp); } // decrement unless already zero

NoDecEnv2: // do a load of envelope data
    smb_push_ret(e, 589); goto LoadEnvelopeData; Return_589:
    smb_write(e, SND_SQUARE1_REG, e->a); // based on offset set by first load

DeathMAltReg: // check for alternate control reg data
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AltRegContentFlag));
    if ((!e->z)) goto DoAltLoad;
    smb_set(e, &e->a, (uint8_t)0x7f); // load this value if zero, the alternate value

DoAltLoad: // if nonzero, and let's move on
    smb_write(e, (SND_SQUARE1_REG + 1), e->a);

HandleTriangleMusic:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)MusicOffset_Triangle));
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Tri_NoteLenCounter, &tmp); smb_dec(e, p_tmp); } // decrement triangle note length
    if ((!e->z)) goto HandleNoiseMusic;
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)MusicOffset_Triangle)); // increment square 1 music offset and fetch data
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)MusicOffset_Triangle, &tmp); smb_inc(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)MusicData) + e->y)));
    if (e->z) goto LoadTriCtrlReg;
    if ((!e->n)) goto TriNoteHandler;
    smb_push_ret(e, 590); goto ProcessLengthData; Return_590: // otherwise, it is length data
    smb_write(e, Tri_NoteLenBuffer, e->a); // save contents of A
    smb_set(e, &e->a, (uint8_t)0x1f);
    smb_write(e, SND_TRIANGLE_REG, e->a); // load some default data for triangle control reg
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)MusicOffset_Triangle)); // fetch another byte
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)MusicOffset_Triangle, &tmp); smb_inc(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)MusicData) + e->y)));
    if (e->z) goto LoadTriCtrlReg;

TriNoteHandler:
    smb_push_ret(e, 591); goto SetFreq_Tri; Return_591:
    smb_set(e, &e->x, (uint8_t)smb_read(e, (uint16_t)Tri_NoteLenBuffer)); // save length in triangle note counter
    smb_write(e, Tri_NoteLenCounter, e->x);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EventMusicBuffer));
    smb_and(e, &e->a, (uint8_t)0b01101110); // check for death music or d4 set on secondary buffer
    if ((!e->z)) goto NotDOrD4;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaMusicBuffer)); // check primary buffer for water or castle level music
    smb_and(e, &e->a, (uint8_t)0b00001010);
    if (e->z) goto HandleNoiseMusic;

NotDOrD4: // if playing water or castle music or any secondary
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_compare(e, e->a, 0x12); // besides death music or d4 set, check length of note
    if (e->c) goto LongN;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EventMusicBuffer)); // check for win castle music again if not playing a long note
    smb_and(e, &e->a, (uint8_t)EndOfCastleMusic);
    if (e->z) goto MediN;
    smb_set(e, &e->a, (uint8_t)0x0f); // load value $0f if playing the win castle music and playing a short
    if ((!e->z)) goto LoadTriCtrlReg;

MediN: // secondary besides death and d4 except win castle or win castle and playing
    smb_set(e, &e->a, (uint8_t)0x1f);
    if ((!e->z)) goto LoadTriCtrlReg;

LongN: // or any secondary (including win castle) except death and d4
    smb_set(e, &e->a, (uint8_t)0xff);

LoadTriCtrlReg:
    smb_write(e, SND_TRIANGLE_REG, e->a); // save final contents of A into control reg for triangle

HandleNoiseMusic:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaMusicBuffer)); // check if playing underground or castle music
    smb_and(e, &e->a, (uint8_t)0b11110011);
    if (e->z) goto ExitMusicHandler;
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)Noise_BeatLenCounter, &tmp); smb_dec(e, p_tmp); } // decrement noise beat length
    if ((!e->z)) goto ExitMusicHandler;

FetchNoiseBeatData:
    smb_set(e, &e->y, (uint8_t)smb_read(e, (uint16_t)MusicOffset_Noise)); // increment noise beat offset and fetch data
    { uint8_t tmp; uint8_t *p_tmp = smb_mut(e, (uint16_t)MusicOffset_Noise, &tmp); smb_inc(e, p_tmp); }
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(smb_w(e, (uint16_t)MusicData) + e->y))); // get noise beat data, if nonzero, branch to handle
    if ((!e->z)) goto NoiseBeatHandler;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)NoiseDataLoopbackOfs)); // if data is zero, reload original noise beat offset
    smb_write(e, MusicOffset_Noise, e->a); // and loopback next time around
    if ((!e->z)) goto FetchNoiseBeatData;

NoiseBeatHandler:
    smb_push_ret(e, 592); goto AlternateLengthHandler; Return_592:
    smb_write(e, Noise_BeatLenCounter, e->a); // store length in noise beat counter
    smb_set(e, &e->a, (uint8_t)e->x);
    smb_and(e, &e->a, (uint8_t)0b00111110); // reload data and erase length bits
    if (e->z) goto SilentBeat;
    smb_compare(e, e->a, 0x30); // check the beat data and play the appropriate
    if (e->z) goto LongBeat;
    smb_compare(e, e->a, 0x20);
    if (e->z) goto StrongBeat;
    smb_and(e, &e->a, (uint8_t)0b00010000);
    if (e->z) goto SilentBeat;
    smb_set(e, &e->a, (uint8_t)0x1c); // short beat data
    smb_set(e, &e->x, (uint8_t)0x03);
    smb_set(e, &e->y, (uint8_t)0x18);
    if ((!e->z)) goto PlayBeat;

StrongBeat:
    smb_set(e, &e->a, (uint8_t)0x1c); // strong beat data
    smb_set(e, &e->x, (uint8_t)0x0c);
    smb_set(e, &e->y, (uint8_t)0x18);
    if ((!e->z)) goto PlayBeat;

LongBeat:
    smb_set(e, &e->a, (uint8_t)0x1c); // long beat data
    smb_set(e, &e->x, (uint8_t)0x03);
    smb_set(e, &e->y, (uint8_t)0x58);
    if ((!e->z)) goto PlayBeat;

SilentBeat:
    smb_set(e, &e->a, (uint8_t)0x10); // silence

PlayBeat:
    smb_write(e, SND_NOISE_REG, e->a); // load beat data into noise regs
    smb_write(e, (SND_NOISE_REG + 2), e->x);
    smb_write(e, (SND_NOISE_REG + 3), e->y);

ExitMusicHandler:
    goto Return;

//------------------------------------------------------------------------

AlternateLengthHandler:
    smb_set(e, &e->x, (uint8_t)e->a); // save a copy of original byte into X
    smb_ror(e, &e->a); // save LSB from original byte into carry
    smb_set(e, &e->a, (uint8_t)e->x); // reload original byte and rotate three times
    smb_rol(e, &e->a); // turning xx00000x into 00000xxx, with the
    smb_rol(e, &e->a); // bit in carry as the MSB here
    smb_rol(e, &e->a);

ProcessLengthData:
    smb_and(e, &e->a, (uint8_t)0b00000111); // clear all but the three LSBs
    e->c = (uint8_t)0;
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)0xf0)); // add offset loaded from first header byte
    smb_add(e, &e->a, (uint8_t)smb_read(e, (uint16_t)NoteLengthTblAdder)); // add extra if time running out music
    smb_set(e, &e->y, (uint8_t)e->a);
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(MusicLengthLookupTbl + e->y))); // load length
    goto Return;

//------------------------------------------------------------------------

LoadControlRegs:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EventMusicBuffer)); // check secondary buffer for win castle music
    smb_and(e, &e->a, (uint8_t)EndOfCastleMusic);
    if (e->z) goto NotECstlM;
    smb_set(e, &e->a, (uint8_t)0x04); // this value is only used for win castle music
    if ((!e->z)) goto AllMus;

NotECstlM:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaMusicBuffer));
    smb_and(e, &e->a, (uint8_t)0b01111101); // check primary buffer for water music
    if (e->z) goto WaterMus;
    smb_set(e, &e->a, (uint8_t)0x08); // this is the default value for all other music
    if ((!e->z)) goto AllMus;

WaterMus: // this value is used for water music and all other event music
    smb_set(e, &e->a, (uint8_t)0x28);

AllMus: // load contents of other sound regs for square 2
    smb_set(e, &e->x, (uint8_t)0x82);
    smb_set(e, &e->y, (uint8_t)0x7f);
    goto Return;

//------------------------------------------------------------------------

LoadEnvelopeData:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)EventMusicBuffer)); // check secondary buffer for win castle music
    smb_and(e, &e->a, (uint8_t)EndOfCastleMusic);
    if (e->z) goto LoadUsualEnvData;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(EndOfCastleMusicEnvData + e->y))); // load data from offset for win castle music
    goto Return;

//------------------------------------------------------------------------

LoadUsualEnvData:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)AreaMusicBuffer)); // check primary buffer for water music
    smb_and(e, &e->a, (uint8_t)0b01111101);
    if (e->z) goto LoadWaterEventMusEnvData;
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(AreaMusicEnvData + e->y))); // load default data from offset for all other music
    goto Return;

//------------------------------------------------------------------------

LoadWaterEventMusEnvData:
    smb_set(e, &e->a, (uint8_t)smb_read(e, (uint16_t)(WaterEventMusEnvData + e->y))); // load data from offset for water music and all other event music
    goto Return;

//------------------------------------------------------------------------
// Return handler
// This emulates the RTS instruction using a generated jump table
//
Return:
    switch (smb_pop_ret(e))
    {
    case 0:
        goto Return_0;
    case 1:
        goto Return_1;
    case 2:
        goto Return_2;
    case 3:
        goto Return_3;
    case 4:
        goto Return_4;
    case 5:
        goto Return_5;
    case 6:
        goto Return_6;
    case 7:
        goto Return_7;
    case 8:
        goto Return_8;
    case 9:
        goto Return_9;
    case 10:
        goto Return_10;
    case 11:
        goto Return_11;
    case 12:
        goto Return_12;
    case 13:
        goto Return_13;
    case 14:
        goto Return_14;
    case 15:
        goto Return_15;
    case 16:
        goto Return_16;
    case 17:
        goto Return_17;
    case 18:
        goto Return_18;
    case 19:
        goto Return_19;
    case 20:
        goto Return_20;
    case 21:
        goto Return_21;
    case 22:
        goto Return_22;
    case 23:
        goto Return_23;
    case 24:
        goto Return_24;
    case 25:
        goto Return_25;
    case 26:
        goto Return_26;
    case 27:
        goto Return_27;
    case 28:
        goto Return_28;
    case 29:
        goto Return_29;
    case 30:
        goto Return_30;
    case 31:
        goto Return_31;
    case 32:
        goto Return_32;
    case 33:
        goto Return_33;
    case 34:
        goto Return_34;
    case 35:
        goto Return_35;
    case 36:
        goto Return_36;
    case 37:
        goto Return_37;
    case 38:
        goto Return_38;
    case 39:
        goto Return_39;
    case 40:
        goto Return_40;
    case 41:
        goto Return_41;
    case 42:
        goto Return_42;
    case 43:
        goto Return_43;
    case 44:
        goto Return_44;
    case 45:
        goto Return_45;
    case 46:
        goto Return_46;
    case 47:
        goto Return_47;
    case 48:
        goto Return_48;
    case 49:
        goto Return_49;
    case 50:
        goto Return_50;
    case 51:
        goto Return_51;
    case 52:
        goto Return_52;
    case 53:
        goto Return_53;
    case 54:
        goto Return_54;
    case 55:
        goto Return_55;
    case 56:
        goto Return_56;
    case 57:
        goto Return_57;
    case 58:
        goto Return_58;
    case 59:
        goto Return_59;
    case 60:
        goto Return_60;
    case 61:
        goto Return_61;
    case 62:
        goto Return_62;
    case 63:
        goto Return_63;
    case 64:
        goto Return_64;
    case 65:
        goto Return_65;
    case 66:
        goto Return_66;
    case 67:
        goto Return_67;
    case 68:
        goto Return_68;
    case 69:
        goto Return_69;
    case 70:
        goto Return_70;
    case 71:
        goto Return_71;
    case 72:
        goto Return_72;
    case 73:
        goto Return_73;
    case 74:
        goto Return_74;
    case 75:
        goto Return_75;
    case 76:
        goto Return_76;
    case 77:
        goto Return_77;
    case 78:
        goto Return_78;
    case 79:
        goto Return_79;
    case 80:
        goto Return_80;
    case 81:
        goto Return_81;
    case 82:
        goto Return_82;
    case 83:
        goto Return_83;
    case 84:
        goto Return_84;
    case 85:
        goto Return_85;
    case 86:
        goto Return_86;
    case 87:
        goto Return_87;
    case 88:
        goto Return_88;
    case 89:
        goto Return_89;
    case 90:
        goto Return_90;
    case 91:
        goto Return_91;
    case 92:
        goto Return_92;
    case 93:
        goto Return_93;
    case 94:
        goto Return_94;
    case 95:
        goto Return_95;
    case 96:
        goto Return_96;
    case 97:
        goto Return_97;
    case 98:
        goto Return_98;
    case 99:
        goto Return_99;
    case 100:
        goto Return_100;
    case 101:
        goto Return_101;
    case 102:
        goto Return_102;
    case 103:
        goto Return_103;
    case 104:
        goto Return_104;
    case 105:
        goto Return_105;
    case 106:
        goto Return_106;
    case 107:
        goto Return_107;
    case 108:
        goto Return_108;
    case 109:
        goto Return_109;
    case 110:
        goto Return_110;
    case 111:
        goto Return_111;
    case 112:
        goto Return_112;
    case 113:
        goto Return_113;
    case 114:
        goto Return_114;
    case 115:
        goto Return_115;
    case 116:
        goto Return_116;
    case 117:
        goto Return_117;
    case 118:
        goto Return_118;
    case 119:
        goto Return_119;
    case 120:
        goto Return_120;
    case 121:
        goto Return_121;
    case 122:
        goto Return_122;
    case 123:
        goto Return_123;
    case 124:
        goto Return_124;
    case 125:
        goto Return_125;
    case 126:
        goto Return_126;
    case 127:
        goto Return_127;
    case 128:
        goto Return_128;
    case 129:
        goto Return_129;
    case 130:
        goto Return_130;
    case 131:
        goto Return_131;
    case 132:
        goto Return_132;
    case 133:
        goto Return_133;
    case 134:
        goto Return_134;
    case 135:
        goto Return_135;
    case 136:
        goto Return_136;
    case 137:
        goto Return_137;
    case 138:
        goto Return_138;
    case 139:
        goto Return_139;
    case 140:
        goto Return_140;
    case 141:
        goto Return_141;
    case 142:
        goto Return_142;
    case 143:
        goto Return_143;
    case 144:
        goto Return_144;
    case 145:
        goto Return_145;
    case 146:
        goto Return_146;
    case 147:
        goto Return_147;
    case 148:
        goto Return_148;
    case 149:
        goto Return_149;
    case 150:
        goto Return_150;
    case 151:
        goto Return_151;
    case 152:
        goto Return_152;
    case 153:
        goto Return_153;
    case 154:
        goto Return_154;
    case 155:
        goto Return_155;
    case 156:
        goto Return_156;
    case 157:
        goto Return_157;
    case 158:
        goto Return_158;
    case 159:
        goto Return_159;
    case 160:
        goto Return_160;
    case 161:
        goto Return_161;
    case 162:
        goto Return_162;
    case 163:
        goto Return_163;
    case 164:
        goto Return_164;
    case 165:
        goto Return_165;
    case 166:
        goto Return_166;
    case 167:
        goto Return_167;
    case 168:
        goto Return_168;
    case 169:
        goto Return_169;
    case 170:
        goto Return_170;
    case 171:
        goto Return_171;
    case 172:
        goto Return_172;
    case 173:
        goto Return_173;
    case 174:
        goto Return_174;
    case 175:
        goto Return_175;
    case 176:
        goto Return_176;
    case 177:
        goto Return_177;
    case 178:
        goto Return_178;
    case 179:
        goto Return_179;
    case 180:
        goto Return_180;
    case 181:
        goto Return_181;
    case 182:
        goto Return_182;
    case 183:
        goto Return_183;
    case 184:
        goto Return_184;
    case 185:
        goto Return_185;
    case 186:
        goto Return_186;
    case 187:
        goto Return_187;
    case 188:
        goto Return_188;
    case 189:
        goto Return_189;
    case 190:
        goto Return_190;
    case 191:
        goto Return_191;
    case 192:
        goto Return_192;
    case 193:
        goto Return_193;
    case 194:
        goto Return_194;
    case 195:
        goto Return_195;
    case 196:
        goto Return_196;
    case 197:
        goto Return_197;
    case 198:
        goto Return_198;
    case 199:
        goto Return_199;
    case 200:
        goto Return_200;
    case 201:
        goto Return_201;
    case 202:
        goto Return_202;
    case 203:
        goto Return_203;
    case 204:
        goto Return_204;
    case 205:
        goto Return_205;
    case 206:
        goto Return_206;
    case 207:
        goto Return_207;
    case 208:
        goto Return_208;
    case 209:
        goto Return_209;
    case 210:
        goto Return_210;
    case 211:
        goto Return_211;
    case 212:
        goto Return_212;
    case 213:
        goto Return_213;
    case 214:
        goto Return_214;
    case 215:
        goto Return_215;
    case 216:
        goto Return_216;
    case 217:
        goto Return_217;
    case 218:
        goto Return_218;
    case 219:
        goto Return_219;
    case 220:
        goto Return_220;
    case 221:
        goto Return_221;
    case 222:
        goto Return_222;
    case 223:
        goto Return_223;
    case 224:
        goto Return_224;
    case 225:
        goto Return_225;
    case 226:
        goto Return_226;
    case 227:
        goto Return_227;
    case 228:
        goto Return_228;
    case 229:
        goto Return_229;
    case 230:
        goto Return_230;
    case 231:
        goto Return_231;
    case 232:
        goto Return_232;
    case 233:
        goto Return_233;
    case 234:
        goto Return_234;
    case 235:
        goto Return_235;
    case 236:
        goto Return_236;
    case 237:
        goto Return_237;
    case 238:
        goto Return_238;
    case 239:
        goto Return_239;
    case 240:
        goto Return_240;
    case 241:
        goto Return_241;
    case 242:
        goto Return_242;
    case 243:
        goto Return_243;
    case 244:
        goto Return_244;
    case 245:
        goto Return_245;
    case 246:
        goto Return_246;
    case 247:
        goto Return_247;
    case 248:
        goto Return_248;
    case 249:
        goto Return_249;
    case 250:
        goto Return_250;
    case 251:
        goto Return_251;
    case 252:
        goto Return_252;
    case 253:
        goto Return_253;
    case 254:
        goto Return_254;
    case 255:
        goto Return_255;
    case 256:
        goto Return_256;
    case 257:
        goto Return_257;
    case 258:
        goto Return_258;
    case 259:
        goto Return_259;
    case 260:
        goto Return_260;
    case 261:
        goto Return_261;
    case 262:
        goto Return_262;
    case 263:
        goto Return_263;
    case 264:
        goto Return_264;
    case 265:
        goto Return_265;
    case 266:
        goto Return_266;
    case 267:
        goto Return_267;
    case 268:
        goto Return_268;
    case 269:
        goto Return_269;
    case 270:
        goto Return_270;
    case 271:
        goto Return_271;
    case 272:
        goto Return_272;
    case 273:
        goto Return_273;
    case 274:
        goto Return_274;
    case 275:
        goto Return_275;
    case 276:
        goto Return_276;
    case 277:
        goto Return_277;
    case 278:
        goto Return_278;
    case 279:
        goto Return_279;
    case 280:
        goto Return_280;
    case 281:
        goto Return_281;
    case 282:
        goto Return_282;
    case 283:
        goto Return_283;
    case 284:
        goto Return_284;
    case 285:
        goto Return_285;
    case 286:
        goto Return_286;
    case 287:
        goto Return_287;
    case 288:
        goto Return_288;
    case 289:
        goto Return_289;
    case 290:
        goto Return_290;
    case 291:
        goto Return_291;
    case 292:
        goto Return_292;
    case 293:
        goto Return_293;
    case 294:
        goto Return_294;
    case 295:
        goto Return_295;
    case 296:
        goto Return_296;
    case 297:
        goto Return_297;
    case 298:
        goto Return_298;
    case 299:
        goto Return_299;
    case 300:
        goto Return_300;
    case 301:
        goto Return_301;
    case 302:
        goto Return_302;
    case 303:
        goto Return_303;
    case 304:
        goto Return_304;
    case 305:
        goto Return_305;
    case 306:
        goto Return_306;
    case 307:
        goto Return_307;
    case 308:
        goto Return_308;
    case 309:
        goto Return_309;
    case 310:
        goto Return_310;
    case 311:
        goto Return_311;
    case 312:
        goto Return_312;
    case 313:
        goto Return_313;
    case 314:
        goto Return_314;
    case 315:
        goto Return_315;
    case 316:
        goto Return_316;
    case 317:
        goto Return_317;
    case 318:
        goto Return_318;
    case 319:
        goto Return_319;
    case 320:
        goto Return_320;
    case 321:
        goto Return_321;
    case 322:
        goto Return_322;
    case 323:
        goto Return_323;
    case 324:
        goto Return_324;
    case 325:
        goto Return_325;
    case 326:
        goto Return_326;
    case 327:
        goto Return_327;
    case 328:
        goto Return_328;
    case 329:
        goto Return_329;
    case 330:
        goto Return_330;
    case 331:
        goto Return_331;
    case 332:
        goto Return_332;
    case 333:
        goto Return_333;
    case 334:
        goto Return_334;
    case 335:
        goto Return_335;
    case 336:
        goto Return_336;
    case 337:
        goto Return_337;
    case 338:
        goto Return_338;
    case 339:
        goto Return_339;
    case 340:
        goto Return_340;
    case 341:
        goto Return_341;
    case 342:
        goto Return_342;
    case 343:
        goto Return_343;
    case 344:
        goto Return_344;
    case 345:
        goto Return_345;
    case 346:
        goto Return_346;
    case 347:
        goto Return_347;
    case 348:
        goto Return_348;
    case 349:
        goto Return_349;
    case 350:
        goto Return_350;
    case 351:
        goto Return_351;
    case 352:
        goto Return_352;
    case 353:
        goto Return_353;
    case 354:
        goto Return_354;
    case 355:
        goto Return_355;
    case 356:
        goto Return_356;
    case 357:
        goto Return_357;
    case 358:
        goto Return_358;
    case 359:
        goto Return_359;
    case 360:
        goto Return_360;
    case 361:
        goto Return_361;
    case 362:
        goto Return_362;
    case 363:
        goto Return_363;
    case 364:
        goto Return_364;
    case 365:
        goto Return_365;
    case 366:
        goto Return_366;
    case 367:
        goto Return_367;
    case 368:
        goto Return_368;
    case 369:
        goto Return_369;
    case 370:
        goto Return_370;
    case 371:
        goto Return_371;
    case 372:
        goto Return_372;
    case 373:
        goto Return_373;
    case 374:
        goto Return_374;
    case 375:
        goto Return_375;
    case 376:
        goto Return_376;
    case 377:
        goto Return_377;
    case 378:
        goto Return_378;
    case 379:
        goto Return_379;
    case 380:
        goto Return_380;
    case 381:
        goto Return_381;
    case 382:
        goto Return_382;
    case 383:
        goto Return_383;
    case 384:
        goto Return_384;
    case 385:
        goto Return_385;
    case 386:
        goto Return_386;
    case 387:
        goto Return_387;
    case 388:
        goto Return_388;
    case 389:
        goto Return_389;
    case 390:
        goto Return_390;
    case 391:
        goto Return_391;
    case 392:
        goto Return_392;
    case 393:
        goto Return_393;
    case 394:
        goto Return_394;
    case 395:
        goto Return_395;
    case 396:
        goto Return_396;
    case 397:
        goto Return_397;
    case 398:
        goto Return_398;
    case 399:
        goto Return_399;
    case 400:
        goto Return_400;
    case 401:
        goto Return_401;
    case 402:
        goto Return_402;
    case 403:
        goto Return_403;
    case 404:
        goto Return_404;
    case 405:
        goto Return_405;
    case 406:
        goto Return_406;
    case 407:
        goto Return_407;
    case 408:
        goto Return_408;
    case 409:
        goto Return_409;
    case 410:
        goto Return_410;
    case 411:
        goto Return_411;
    case 412:
        goto Return_412;
    case 413:
        goto Return_413;
    case 414:
        goto Return_414;
    case 415:
        goto Return_415;
    case 416:
        goto Return_416;
    case 417:
        goto Return_417;
    case 418:
        goto Return_418;
    case 419:
        goto Return_419;
    case 420:
        goto Return_420;
    case 421:
        goto Return_421;
    case 422:
        goto Return_422;
    case 423:
        goto Return_423;
    case 424:
        goto Return_424;
    case 425:
        goto Return_425;
    case 426:
        goto Return_426;
    case 427:
        goto Return_427;
    case 428:
        goto Return_428;
    case 429:
        goto Return_429;
    case 430:
        goto Return_430;
    case 431:
        goto Return_431;
    case 432:
        goto Return_432;
    case 433:
        goto Return_433;
    case 434:
        goto Return_434;
    case 435:
        goto Return_435;
    case 436:
        goto Return_436;
    case 437:
        goto Return_437;
    case 438:
        goto Return_438;
    case 439:
        goto Return_439;
    case 440:
        goto Return_440;
    case 441:
        goto Return_441;
    case 442:
        goto Return_442;
    case 443:
        goto Return_443;
    case 444:
        goto Return_444;
    case 445:
        goto Return_445;
    case 446:
        goto Return_446;
    case 447:
        goto Return_447;
    case 448:
        goto Return_448;
    case 449:
        goto Return_449;
    case 450:
        goto Return_450;
    case 451:
        goto Return_451;
    case 452:
        goto Return_452;
    case 453:
        goto Return_453;
    case 454:
        goto Return_454;
    case 455:
        goto Return_455;
    case 456:
        goto Return_456;
    case 457:
        goto Return_457;
    case 458:
        goto Return_458;
    case 459:
        goto Return_459;
    case 460:
        goto Return_460;
    case 461:
        goto Return_461;
    case 462:
        goto Return_462;
    case 463:
        goto Return_463;
    case 464:
        goto Return_464;
    case 465:
        goto Return_465;
    case 466:
        goto Return_466;
    case 467:
        goto Return_467;
    case 468:
        goto Return_468;
    case 469:
        goto Return_469;
    case 470:
        goto Return_470;
    case 471:
        goto Return_471;
    case 472:
        goto Return_472;
    case 473:
        goto Return_473;
    case 474:
        goto Return_474;
    case 475:
        goto Return_475;
    case 476:
        goto Return_476;
    case 477:
        goto Return_477;
    case 478:
        goto Return_478;
    case 479:
        goto Return_479;
    case 480:
        goto Return_480;
    case 481:
        goto Return_481;
    case 482:
        goto Return_482;
    case 483:
        goto Return_483;
    case 484:
        goto Return_484;
    case 485:
        goto Return_485;
    case 486:
        goto Return_486;
    case 487:
        goto Return_487;
    case 488:
        goto Return_488;
    case 489:
        goto Return_489;
    case 490:
        goto Return_490;
    case 491:
        goto Return_491;
    case 492:
        goto Return_492;
    case 493:
        goto Return_493;
    case 494:
        goto Return_494;
    case 495:
        goto Return_495;
    case 496:
        goto Return_496;
    case 497:
        goto Return_497;
    case 498:
        goto Return_498;
    case 499:
        goto Return_499;
    case 500:
        goto Return_500;
    case 501:
        goto Return_501;
    case 502:
        goto Return_502;
    case 503:
        goto Return_503;
    case 504:
        goto Return_504;
    case 505:
        goto Return_505;
    case 506:
        goto Return_506;
    case 507:
        goto Return_507;
    case 508:
        goto Return_508;
    case 509:
        goto Return_509;
    case 510:
        goto Return_510;
    case 511:
        goto Return_511;
    case 512:
        goto Return_512;
    case 513:
        goto Return_513;
    case 514:
        goto Return_514;
    case 515:
        goto Return_515;
    case 516:
        goto Return_516;
    case 517:
        goto Return_517;
    case 518:
        goto Return_518;
    case 519:
        goto Return_519;
    case 520:
        goto Return_520;
    case 521:
        goto Return_521;
    case 522:
        goto Return_522;
    case 523:
        goto Return_523;
    case 524:
        goto Return_524;
    case 525:
        goto Return_525;
    case 526:
        goto Return_526;
    case 527:
        goto Return_527;
    case 528:
        goto Return_528;
    case 529:
        goto Return_529;
    case 530:
        goto Return_530;
    case 531:
        goto Return_531;
    case 532:
        goto Return_532;
    case 533:
        goto Return_533;
    case 534:
        goto Return_534;
    case 535:
        goto Return_535;
    case 536:
        goto Return_536;
    case 537:
        goto Return_537;
    case 538:
        goto Return_538;
    case 539:
        goto Return_539;
    case 540:
        goto Return_540;
    case 541:
        goto Return_541;
    case 542:
        goto Return_542;
    case 543:
        goto Return_543;
    case 544:
        goto Return_544;
    case 545:
        goto Return_545;
    case 546:
        goto Return_546;
    case 547:
        goto Return_547;
    case 548:
        goto Return_548;
    case 549:
        goto Return_549;
    case 550:
        goto Return_550;
    case 551:
        goto Return_551;
    case 552:
        goto Return_552;
    case 553:
        goto Return_553;
    case 554:
        goto Return_554;
    case 555:
        goto Return_555;
    case 556:
        goto Return_556;
    case 557:
        goto Return_557;
    case 558:
        goto Return_558;
    case 559:
        goto Return_559;
    case 560:
        goto Return_560;
    case 561:
        goto Return_561;
    case 562:
        goto Return_562;
    case 563:
        goto Return_563;
    case 564:
        goto Return_564;
    case 565:
        goto Return_565;
    case 566:
        goto Return_566;
    case 567:
        goto Return_567;
    case 568:
        goto Return_568;
    case 569:
        goto Return_569;
    case 570:
        goto Return_570;
    case 571:
        goto Return_571;
    case 572:
        goto Return_572;
    case 573:
        goto Return_573;
    case 574:
        goto Return_574;
    case 575:
        goto Return_575;
    case 576:
        goto Return_576;
    case 577:
        goto Return_577;
    case 578:
        goto Return_578;
    case 579:
        goto Return_579;
    case 580:
        goto Return_580;
    case 581:
        goto Return_581;
    case 582:
        goto Return_582;
    case 583:
        goto Return_583;
    case 584:
        goto Return_584;
    case 585:
        goto Return_585;
    case 586:
        goto Return_586;
    case 587:
        goto Return_587;
    case 588:
        goto Return_588;
    case 589:
        goto Return_589;
    case 590:
        goto Return_590;
    case 591:
        goto Return_591;
    case 592:
        goto Return_592;
    }
}

