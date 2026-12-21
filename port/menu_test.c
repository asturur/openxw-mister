// Capture-only integration tests. Use the same snapshots as the SDL adapter.
#include "menu.h"
#include "gl98.h"
#include "effects.h"
#include "xw_runtime/runtime/flight_sim.h"
#include "xw_runtime/input/input_bridge.h"
#include "xw_runtime/input/controller_mapping.h"
#include "xw_runtime/config/config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int tick, stage, live, done;
static void key(AeronInputSnapshot *in, int k)
{
    in->key_pressed[k]=in->key_released[k]=in->key_typed[k]=1;
    in->key_events[in->key_event_count++]=(AeronKeyEvent){{k,0},1,0};
    in->key_events[in->key_event_count++]=(AeronKeyEvent){{k,0},0,0};
}
static void check(int ok,const char *reason)
{
    if(!ok) { fprintf(stderr,"Settings test failed: %s\n",reason); exit(2); }
}
void test_menu_input(AeronInputSnapshot *in)
{
    static int initialized;
    if(!initialized && getenv("XW_FX_TEST")) {
        initialized=1;
        fx_mask=atoi(getenv("XW_FX_TEST"));
    }
    const char *test=getenv("XW_MENU_TEST");
    if(!test) return;
    AeronControllerSnapshot *p=in->controllers;
    *p=(AeronControllerSnapshot){.connected=1,.kind=AERON_CONTROLLER_KIND_GAMEPAD,.instance_id=1,
        .gamepad_available_buttons=32767,.gamepad_available_axes=63,
        .name="Test gamepad",.guid="0123456789abcdef0123456789abcdef"};
    if(!strcmp(test,"shortcuts")) {
        // Exercise the frontend where Start used to duplicate Select.
        if(!tick && !XwInput_SettingsShortcutAllowed()) return;
        ++tick;
        if(tick==3 || tick==9) p->gamepad_pressed_buttons=1u<<AERON_GAMEPAD_BUTTON_START;
        if(tick==5) check(!menu_open(),"Start opened settings");
        if(tick==6 || tick==12 || tick==16) p->gamepad_pressed_buttons=1u<<AERON_GAMEPAD_BUTTON_BACK;
        if(tick==8) check(menu_open(),"Select did not open settings");
        if(tick==11) check(menu_open(),"Start closed settings");
        if(tick==14) check(!menu_open(),"Select did not close settings");
        if(tick==18) {
            check(menu_open(),"Select did not reopen settings");
            done=1;
        }
        return;
    }
    if(!menu_open() && !XwFlightSim_IsPlayerControl()) return;
    if(++tick>440) check(0,"timeout");
    if(!strcmp(test,"effects") || !strcmp(test,"effectsmenu")) {
        if(tick==5 || tick==34) key(in,AERON_KEY_ESCAPE);
        if(tick==7) key(in,AERON_KEY_TAB);
        if(tick>=9 && tick<=31 && tick%2) {
            key(in,tick%4==1?AERON_KEY_DOWN:AERON_KEY_RIGHT);
        }
        if(tick==33 && !strcmp(test,"effectsmenu")) done=1;
        if(tick==37) {
            check(!menu_open() && fx_mask==63,"effects not enabled");
            fx_mask=0;
            menu_load_effects();
            check(fx_mask==63,"effects not saved");
            key(in,AERON_KEY_TAB);
        }
        if(tick==43) {
            for(int i=0;i<FX_COUNT;i++) check(!fx_enabled(i),"Classic leaked a Modern effect");
            key(in,AERON_KEY_TAB);
        }
        if(tick==49) {
            for(int i=0;i<FX_COUNT;i++) check(fx_enabled(i),"Modern effect lost after Tab");
            // Optional isolated effect capture from the same chase camera.
            if(getenv("XW_CHASE_FX")) fx_mask=atoi(getenv("XW_CHASE_FX"));
            key(in,AERON_KEY_F1+2);
        }
        if(tick>=52 && tick<=82) {
            p->gamepad_buttons=1u<<AERON_GAMEPAD_BUTTON_SOUTH;
            if(tick==52) p->gamepad_pressed_buttons=p->gamepad_buttons;
        }
        if(tick==80) done=1;
        return;
    }
    if(!strcmp(test,"axes")) {
        // Move the virtual menu mouse down, invert pitch on Pad, repeat.
        static int original;
        p->gamepad_axes[AERON_GAMEPAD_AXIS_LEFTY]=24000;
        if(tick==5 || tick==30) {
            int cursor=XwControllerMapping_MenuAxis(XW_INPUT_AXIS_PITCH);
            int flight=XwControllerMapping_Axis(XW_INPUT_AXIS_PITCH);
            fprintf(stderr,"Pitch test: menu %d flight %d\n",cursor,flight);
            check(cursor>0 && abs(flight)==cursor,"menu cursor followed pitch inversion");
            if(tick==5) {
                original=flight;
                key(in,AERON_KEY_ESCAPE);
            } else {
                check(flight==-original,"flight pitch did not invert");
                done=1;
            }
        }
        if(tick==7 || tick==9 || tick==11) key(in,AERON_KEY_TAB);
        if(tick>=13 && tick<=21 && tick%2) key(in,AERON_KEY_DOWN);
        if(tick==23) key(in,AERON_KEY_RIGHT);
        if(tick==25) key(in,AERON_KEY_ESCAPE);
        return;
    }
    if(!strcmp(test,"renderer")) {
        if(tick==5 || tick==11 || tick==20 || tick==26) key(in,AERON_KEY_ESCAPE);
        if(tick==7) key(in,AERON_KEY_DOWN);
        if(tick==9) key(in,AERON_KEY_RIGHT);
        if(tick==15) {
            check(!gl98_modern && !menu_open(),"Game renderer failed");
            check(!AeronConfigFile_GetBool(XwConfig_UserDocument(),XW_MODERN_KEY,1),"Classic not saved");
            key(in,AERON_KEY_TAB);
        }
        if(tick==18) check(gl98_modern,"temporary toggle failed");
        if(tick==22) key(in,AERON_KEY_TAB);
        if(tick==31) {
            check(gl98_modern && !menu_open(),"unrelated save lost live renderer");
            check(!AeronConfigFile_GetBool(XwConfig_UserDocument(),XW_MODERN_KEY,1),"Tab changed preference");
            done=1;
        }
        return;
    }
    if(!strcmp(test,"toggle") || !strcmp(test,"classic")) {
        if(tick==5 || tick==18) key(in,AERON_KEY_TAB);
        if(tick==15) {
            check(!gl98_modern && !menu_open(),"Tab did not select Classic");
            if(!strcmp(test,"classic")) done=1;
        }
        if(tick==30) {
            check(gl98_modern && !menu_open(),"Tab did not restore Modern");
            done=1;
        }
        return;
    }
    if(!strcmp(test,"switch")) {
        if(!menu_open()) live++;
        const char *order=getenv("XW_EXPECT_FLIGHTS");
        check(order && strlen(order)>=4 && stage*2+1<strlen(order),"missing expected flight order");
        const char *year=order+2*stage;
        int expected=10*(year[0]-'0')+(year[1]-'0');
        if(live==5 && !menu_open()) {
            int active=XwGameVersion_Year(XwProfile_ActiveFlight()->version);
            fprintf(stderr,"Settings test: flying %d\n",active);
            check(active==1900+expected,"wrong flight engine");
            if(!year[2]) { done=1; return; }
            key(in,AERON_KEY_ESCAPE);
        } else if(live==6 && !menu_open()) {
            check(!strncmp(XwConfig_Settings()->flight_version+2,year+2,2),"unsaved selection");
            check(XwGameVersion_Year(XwProfile_ActiveFlight()->version)==1900+expected,"current mission changed");
        } else if(live==7) {
            // Exercise both render paths while a different edition is pending.
            key(in,AERON_KEY_TAB);
        } else if(live==14) {
            check(!gl98_modern,"Classic failed during edition switch");
            check(XwGameVersion_Year(XwProfile_ActiveFlight()->version)==1900+expected,"renderer changed edition");
            key(in,AERON_KEY_TAB);
        } else if(live==22) {
            check(gl98_modern,"Modern failed during edition switch");
            key(in,AERON_KEY_A+7);  // H leaves the Proving Grounds.
            stage++;
            live=0;
        }
        if(menu_open()) {
            static int edit;
            key(in,edit?AERON_KEY_ESCAPE:AERON_KEY_RIGHT);
            edit=!edit;
        }
        return;
    }
    if(tick==5) p->gamepad_pressed_buttons=1u<<AERON_GAMEPAD_BUTTON_BACK;
    if(tick==7) {
        check(menu_open(),"Select did not open settings");
        if(!strcmp(test,"settings")) { done=1; return; }
    }
    if(tick==8 || tick==10 || tick==12) p->gamepad_pressed_buttons=1u<<AERON_GAMEPAD_BUTTON_RIGHT_SHOULDER;
    if(tick==14) key(in,AERON_KEY_PAGEDOWN);
    if(tick>=16 && tick<=22 && !(tick%2)) key(in,AERON_KEY_DOWN);
    if(tick==23 && !strcmp(test,"pad")) done=1;
    if(tick==24 || tick==28 || tick==30) p->gamepad_pressed_buttons=1u<<AERON_GAMEPAD_BUTTON_SOUTH;
    if(tick==32) key(in,AERON_KEY_ESCAPE);
    if(tick==38) {
        check(!menu_open(),"failed to close");
        const XwControllerProfile *map=&XwConfig_Settings()->controller.models[0].profile;
        int found=0;
        for(int i=0;i<map->binding_count;i++)
            if(map->bindings[i].source.kind==AERON_CONTROLLER_DIGITAL_BUTTON &&
               map->bindings[i].source.index==AERON_GAMEPAD_BUTTON_SOUTH)
                found=map->bindings[i].action==XW_INPUT_ACTION_CYCLE_WEAPON_GROUP;
        check(found,"pad binding missing");
        done=1;
    }
}
int test_menu_done(void) { return done; }
