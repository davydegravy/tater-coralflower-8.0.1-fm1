/* SPDX-License-Identifier: GPL-3.0-only
 * Shared SLOOP-style canvas with C4 scenes and two-dimensional palette ownership. */
#include "../tater_cf_canvas.h"
static int tcf_control_fill(unsigned tag)
{
    if (tag>=TC_DIAL_FRAME) {
        unsigned encoder=tag-TC_DIAL_FRAME,n;
        const uint8_t *p=cf4_field(&tcf.engine,CF4_UNTIL,&n);
        while (n) {
            unsigned size=*p++;
            if (p[0]==CF4C_DIAL && size==6 && p[2]==encoder) {
                cf4_dial d=cf4_native_dial(p[1],p[2]);
                return cf4_dial_fill(&tcf.dial,d,cf4_dial_goal(p+1,d));
            }
            p+=size; n-=size+1;
        }
        p=cf4_field(&tcf.engine,CF4_DO,&n);
        const uint8_t *goal=tcf_song_goal();
        if (goal && encoder==3 && n==3 && p[0]==6 && p[1]==encoder) {
            sq_song_t g=sq_st.song;
            int left=tcf_song_move(&g,goal,p[2]==255?-1:1);
            if (!left) return 0;
            cf4_dial travel={-left,-SQ_SONG,SQ_SONG,1,0};
            return cf4_dial_fill(&tcf.dial,travel,0);
        }
        if (p && tcf.engine.action<n/3) {
            p+=3*tcf.engine.action;
            if (p[0]==6 && p[1]==encoder && p[2]) {
                int goal=(int8_t)p[2],span=goal<0?-goal:goal;
                int fill=clampi(tcf.engine.turns,0,span)*255/span;
                return goal<0?-fill:fill;
            }
        }
        return 0;
    }
    if (tag<TC_CONTROL_FRAME) return 0;
    unsigned id=tag-TC_CONTROL_FRAME;
    if (id>=14) return ((fm1_in.notes|tcf.demo_owned)&(1u<<(id-14)))?255:0;
    if (tcf.engine.phase==CF4_SHOW && id==tcf_show_button()) return 255;
    return (fm1_in.buttons&(1u<<panel.btn[tcf_button_map[id]]))?255:0;
}
/* A disabled parameter cannot respond until the learner switches the effect
 * back on. Keep the original target and return to its scene immediately. */
static int tcf_fx_bypassed(void)
{
    if (cu.scr!=SCR_FX || cu.pop || tcf.engine.phase!=CF4_ACTION || cfx_is_on(cfx_sel())) return 0;
    unsigned n;
    const uint8_t *p=cf4_field(&tcf.engine,CF4_UNTIL,&n);
    while (n) {
        unsigned size=*p++;
        if (size==6 && p[0]==CF4C_DIAL && p[1]==cf4_current_page() && p[2]>=3) return 1;
        p+=size; n-=size+1;
    }
    return 0;
}
static const uint8_t *tcf_visible_scene(void)
{
    if (tcf.transfer || tcf.view!=TCF_STEP || tcf.engine.phase==CF4_HELP || tcf.engine.phase==CF4_ERROR) return 0;
    return tcf.take || tcf_take_stop_hint() || tcf_song_stop_hint() || tcf_grid_hint() || tcf_edit_hint() || tcf_select_redirect() || (!cu.pop && tcf_sel_redirect()) || tcf_fx_bypassed()?0:tcf.engine.scene;
}
static int tcf_strip(void)
{
    const uint8_t *s=tcf_visible_scene();
    return s && s[0];
}
static uint16_t tcf_pixel(unsigned x,unsigned y,unsigned color)
{
    if (x>=tcf.overlay_width || y<tcf.overlay_top || y>=tcf.overlay_end) return fb_lut[color];
    uint16_t v=tcf_colors[color&31];
    if (color&32) v=(uint16_t)(0xfe54+0x9000-v);
    return (uint16_t)((v>>8)|(v<<8));
}
static void tcf_overlay(void)
{
    const uint8_t *s=tcf_visible_scene();
    if (!s || !s[0]) return;
    fb_clip(0,tcf.overlay_top,tcf.overlay_width,tcf.overlay_end);
    fb_rect(0,tcf.overlay_top,tcf.overlay_width,tcf.overlay_end-tcf.overlay_top,0);
    tcf_scene(s,tcf.engine.scene_size); fb_unclip(); tcf_painted();
}
/* Layout follows the 240 x 240 SLOOP 2.8.5 collection screens. */
static void tcf_title(const char *title,int y)
{
    int large=tcf.bank && tcf_width(tcf_font(1),title,str_len(title))<=315;
    const uint8_t *font=tcf_font(large);
    for (unsigned row=0;*title && row<(large?2u:3u);row++) {
        unsigned n=0,word=0;
        while (title[n] && tcf_width(font,title,n+1)<=(tcf.bank?212u:216u)) {
            if (title[n]==' ') word=n;
            n++;
        }
        if (!n) return;
        if (title[n] && title[n]!=' ' && word) n=word;
        tcf_text(120,y,large,title,n);
        title+=n; while (*title==' ') title++;
        y+=large?36:24;
    }
}
static void tcf_select_hint(int y)
{
    const uint8_t *font=tcf_font(0);
    const char *hint="< Turn  SELECT |  >";
    int x=120-tcf_width(font,hint,19)/2;
    tcf_frame(x+tcf_width(font,hint,7),y-4,tcf_width(font,hint+7,10),font[3]+8,0);
    tcf_center(y,hint);
}
static void tcf_browse(void)
{
    const tc_menu *m=&tcf.browse;
    const uint8_t *font=tcf_font(0);
    const char *title=tc_menu_title(m);
    unsigned first=clampi((int)m->index-1,0,m->count>3?m->count-3:0);
    tcf_text(120,13,1,title,str_len(title));
    tcf_select_hint(54);
    for (unsigned i=first;i<m->count && i<first+3;i++) {
        int y=86+35*(i-first);
        if (i==m->index) for (int j=0;j<9;j++) {
            int d=(8-j)*3/4;
            fb_rect(15+j,y+6-d,1,2*d+1,7);
        }
        const char *s=tc_menu_label(m,tcf.bank,i);
        unsigned n=str_len(s);
        while (tcf_width(font,s,n)>161) n--;
        tcf_text(34+tcf_width(font,s,n)/2,y,0,s,n);
        if (m->page) {
            char total[4]; fmt_int(total,m->row[i].count);
            n=str_len(total);
            tcf_text(222-(tcf_width(font,total,n)+1)/2,y,0,total,n);
        }
    }
    tcf_choice(0,m->page?"Back":"Home"); tcf_choice(1,"Open");
}
static void tcf_byline(int y,const char *value,unsigned lesson)
{
    char line[32]="by "; /* Validated bank labels are at most 24 bytes. */
    if (lesson) {
        fmt_int(line,lesson);
        unsigned n=str_len(line);
        line[n++]='.'; line[n++]=' '; line[n]=0;
    }
    memcpy(line+str_len(line),value,str_len(value)+1);
    if (tcf_width(tcf_font(0),line,str_len(line))<=216) value=line;
    unsigned n=str_len(value);
    while (tcf_width(tcf_font(0),value,n)>216) n--;
    tcf_text(120,y,0,value,n);
}
static void tcf_fx_hint(unsigned effect,int bypass)
{
    /* Use the same directional glyphs and rounded ring as authored turns. */
    unsigned pos=0;
    while (pos<CFX_N && cs.fx.order[pos]!=effect) pos++;
    const char *dial=bypass?"KNOB1 }":pos<cu.fx_pos?"SELECT {":"SELECT }";
    unsigned len=bypass?7:8;
    const uint8_t *font=tcf_font(0);
    unsigned width=tcf_width(font,dial,len)+8;
    tcf_center(48,bypass?"Turn on":"Select");
    tcf_center(78,CFX_NAME[effect]);
    tcf_frame((240-width)/2,119,width,font[3]+8,0);
    tcf_text(120,123,0,dial,len);
}
static int tcf_draw(void)
{
    tcf.overlay_top=tcf.overlay_end=tcf.overlay_width=0;
    if (!tcf.view && !tcf.transfer) return 0;
    if (tcf_strip()) {
        const uint8_t *s=tcf_visible_scene();
        tcf.overlay_top=tc_scene_top(s); tcf.overlay_end=tc_scene_end(s); tcf.overlay_width=tc_scene_width(s);
        cf_palette_build(); return 0;
    }
    tcf_palette(); fb_unclip(); fb_fill(0);
    if (tcf.transfer) { tcf_center(90,"Loading lessons..."); return 1; }
    if (tcf.view==TCF_ENTER || tcf.view==TCF_RESTORE || tcf.view==TCF_FAULT) {
        tcf_center(65,tcf.view==TCF_ENTER?"Preparing lesson...":tcf.view==TCF_RESTORE?"Restoring your sounds...":"Session is paused.");
        tcf_center(110,"Release all controls.");
        if (tcf.view==TCF_FAULT) tcf_choice(1,"Retry");
        if (tcf.view==TCF_FAULT && !tcf_session.valid && !tcf.restore_phase) tcf_choice(0,"Cancel");
        return 1;
    }
    if (tcf.view==TCF_STEP) {
        if (tcf.engine.phase==CF4_HELP) {
            tcf_center(65,"Need a hand?");
            unsigned n;
            const uint8_t *goal=cf4_field(&tcf.engine,CF4_UNTIL,&n);
            if (tcf.show_offer && n && goal[1]==CF4C_DRUM_SET) tcf_center(101,"Add missing hits?");
            if (tcf.show_offer && n && goal[1]==CF4C_NOTE_SET) tcf_center(101,"Add missing notes?");
            tcf_choice(0,"Try again"); tcf_choice(1,tcf.show_offer?"Show me":"Continue");
        } else if (tcf.engine.phase==CF4_ERROR) {
            if (tcf.missing_sound) {
                unsigned engine=tcf.missing_sound&128?ENGI_VA:ENGI_FM6;
                unsigned fk=tcf.missing_sound&127;
                tcf_center(54,"Factory sound missing");
                if (fk<ENGINES[engine]->npresets) tcf_center(79,ENGINES[engine]->presets[fk].name);
            } else tcf_center(65,"This step cannot run.");
            tcf_choice(0,"Lesson menu");
        } else if (tcf.take) {
            char progress[]="000 / 000";
            unsigned n=tcf_take_count();
            for (unsigned i=0;i<=6;i+=6) {
                unsigned value=i?tcf.take_goal:n;
                progress[i]=value>=100?'1':' ';
                progress[i+1]=value>=10?'0'+value/10%10:' ';
                progress[i+2]='0'+value%10;
            }
            tcf_center(48,tcf.take_track==SQ_DRUMS?sq_lane_name(tcf.take_lane):SQ_TRK_NAME[tcf.take_track]);
            tcf_center(89,cf_sn.sq_cin?"Count in":tcf.take_wrote && n>=tcf.take_goal?"Release keys":"Recording");
            tcf_center(132,progress);
            if (tcf.take_track==SQ_DRUMS) tcf_center(170,"Tap the lit drum");
        } else if (tcf_take_stop_hint() || tcf_song_stop_hint()) {
            tcf_center(70,tcf_take_stop_hint()?"Stop to record":"Stop to arrange");
            const uint8_t *font=tcf_font(0);
            unsigned w=tcf_width(font,"PLAY",4)+8;
            tcf_frame((240-w)/2,112,w,font[3]+8,tcf_control_fill(TC_CONTROL_FRAME+12));
            tcf_text(120,116,0,"PLAY",4);
        } else if (tcf_grid_hint()) {
            if (tcf_grid_hint()>28) {
                unsigned pos=tcf_grid_hint()-29;
                char label[]="Bar 1 step 00";
                label[4]=(char)('1'+pos/16);
                label[11]=(char)('0'+(pos%16+1)/10);
                label[12]=(char)('0'+(pos%16+1)%10);
                tcf_center(70,label); tcf_select_hint(116);
            } else if (tcf_grid_hint()==28) {
                char label[]="Find bar 1";
                label[9]=(char)('1'+tcf_grid_hit()[3]);
                tcf_center(70,label); tcf_select_hint(116);
            } else tcf_center(90,"Tap the lit drum");
        } else if (tcf_edit_hint()) {
            unsigned hint=tcf_edit_hint();
            if (hint<=27) tcf_center(90,"Tap the lit key");
            else if (hint==TCF_EDIT_LEFT || hint==TCF_EDIT_RIGHT) {
                const char *dial=hint==TCF_EDIT_LEFT?"SELECT {":"SELECT }";
                unsigned w=tcf_width(tcf_font(0),dial,8)+8;
                tcf_center(70,"Change edit page");
                tcf_frame((240-w)/2,112,w,tcf_font(0)[3]+8,0);
                tcf_text(120,116,0,dial,8);
            } else if (hint>=TCF_EDIT_BASIC && hint<=TCF_EDIT_VINYL) {
                static const char *const labels[]={"Basic","Morph","Noise","White","Brown","Vinyl"};
                unsigned w=tcf_width(tcf_font(0),"KNOB1 |",7)+8;
                tcf_center(48,hint<TCF_EDIT_WHITE?"Oscillator mode":"Noise type");
                tcf_center(78,labels[hint-TCF_EDIT_BASIC]);
                tcf_frame((240-w)/2,119,w,tcf_font(0)[3]+8,0);
                tcf_text(120,123,0,"KNOB1 |",7);
            } else {
                tcf_center(70,cu.edit_part==CF_PART_LAYER?"Retry layer sound":"Return to HOME");
                tcf_center(110,hint==TCF_EDIT_VA?"Choose a VA sound":"Choose an FM6 sound");
            }
        } else if (!cu.pop && tcf_sel_redirect()) {
            unsigned key=tcf_sel_redirect()-1;
            if (cf4_sel_index(key)<0) {
                tcf_center(70,cf_key_is_upper(key)?"Use Top or Top Lock":"Use Side or Side Lock");
                unsigned w=tcf_width(tcf_font(0),"ALGORITHM |",11)+8;
                tcf_frame((240-w)/2,112,w,tcf_font(0)[3]+8,0);
                tcf_text(120,116,0,"ALGORITHM |",11);
            } else {
                cf4_dial d=cf4_native_dial(CF4_SEL,0);
                int delta=cf4_dial_distance(d,d.value,cf4_sel_index(key),0);
                const char *dial=delta<0?"SELECT {":"SELECT }";
                unsigned w=tcf_width(tcf_font(0),dial,8)+8;
                tcf_center(70,"Find the lit key");
                tcf_frame((240-w)/2,112,w,tcf_font(0)[3]+8,0);
                tcf_text(120,116,0,dial,8);
            }
        } else if (tcf_select_redirect()) {
            unsigned page=tcf_select_redirect();
            if (cf4_track_page(page)) {
                unsigned row=page-CF4_TRACK_CHORDS;
                const char *dial=row<squ.trk?"ALGORITHM {":"ALGORITHM }";
                unsigned w=tcf_width(tcf_font(0),dial,11)+8;
                tcf_center(70,SQ_TRK_NAME[row]);
                tcf_frame((240-w)/2,112,w,tcf_font(0)[3]+8,0);
                tcf_text(120,116,0,dial,11);
            } else if (cf4_env_page(page)) {
                static const char *const names[]={"Chord + bass","Chord","Bass","Layer"};
                tcf_center(70,names[page-CF4_ENV_LINKED]);
                tcf_select_hint(116);
            } else if (page>=CF4_FX_FILTER && page<=CF4_FX_PHASER) tcf_fx_hint(page-CF4_FX_FILTER,0);
            else {
                tcf_center(70,cf4_grid_page(page)?(cf4_grid_pat(page)?"Pick pattern B":"Pick pattern A"):
                    page==CF4_SEQ?"Pick Sequencer":page==CF4_TRACKS?"Pick a pattern":
                    page==CF4_SONG?"Pick Song":page==CF4_RHYTHM?"Pick Rhythm machine":
                    page==CF4_FEEL?"Open ARP Feel":"Open ARP Pattern");
                tcf_select_hint(116);
            }
        } else if (tcf_fx_bypassed()) {
            tcf_fx_hint(cfx_sel(),1);
        } else if (tcf.engine.scene) tcf_scene(tcf.engine.scene,tcf.engine.scene_size);
        else {
            tcf_center(65,tcf.engine.phase==CF4_DEMO?"Listen...":tcf.engine.phase==CF4_LISTEN?"Your turn":"Wait...");
            tcf_center(110,"Follow the key lights.");
        }
        return 1;
    }
    if (tcf.view==TCF_WELCOME) {
        tcf_center(25,"TATER"); tcf_center(60,"CoralFlower 8.0.1");
        tcf_center(96,tcf.course?"Learn by playing":"No C4 lessons loaded");
        tcf_center(128,"CoralFlower / ChoralRoot"); tcf_center(153,"Felucca / Teachie Beachie");
        tcf_choice(0,"Just play");
        if (tcf.course) tcf_choice(1,tcf.bank?"Start lesson":"Lessons");
    } else if (tcf.view==TCF_LIST || tcf.view==TCF_DONE) {
        int done=tcf.view==TCF_DONE;
        if (!done && tcf.bank && tcf.browse.page!=TC_MENU_LESSONS) {
            tcf_browse(); return 1;
        }
        unsigned number=done?tcf.lesson:tcf_selection();
        const char *title=(const char *)cf4_lesson(&tcf.engine,number)+2;
        if (tcf.bank) {
            const char *creator=tc_bank_label(tcf.bank,number,0);
            if (done) tcf_center(18,"Lesson complete!");
            else tcf_select_hint(18);
            tcf_byline(46,tc_bank_label(tcf.bank,number,1),number);
            tcf_title(title,72);
            if (*creator && !tcf.error && !tcf.storage_error) tcf_byline(158,creator,0);
        } else {
            char label[24]="Lesson "; fmt_int(label+7,number);
            if (done) tcf_center(25,"Lesson complete!"); else tcf_select_hint(25);
            tcf_center(58,label); tcf_title(title,86);
        }
        if (tcf.error==2) tcf_center(165,"Finish restore first.");
        else if (tcf.error) tcf_center(165,cf_sn.arp_latched?"Turn ARP Latch off.":"Stop music. Release keys.");
        else if (tcf.storage_error) tcf_center(165,"Progress was not saved.");
        tcf_choice(0,done?"Replay":tcf.bank?"Back":"Home");
        tcf_choice(1,done?"Next":"Begin");
    } else if (tcf.view==TCF_SAVING) {
        tcf_center(65,"Saving music...");
        tcf_center(106,"Leave power on");
        if (fm1_ms-tcf.session_ms>=20000) {
            tcf_center(148,tcf_edit_count()?"Edits still pending":"Save still pending");
            tcf_choice(0,"Leave");
        }
    } else if (tcf.view==TCF_KEEP) {
        const cf4_session_snapshot *s=&tcf_session;
        const char *blocked=tcf_keep_block(s);
        if (blocked) {
            tcf_center(52,"Cannot keep music");
            tcf_center(94,blocked);
            tcf_center(132,"Practice can continue");
        } else {
            char slots[]="Use A + B";
            slots[4]=(char)('A'+s->keep_to[0]);
            if (tcf_keep_count(s)==2) slots[8]=(char)('A'+s->keep_to[1]);
            else slots[5]=0;
            tcf_center(18,slots);
            tcf_center(55,s->keep_blank?"Keep tempo + mix":"Keep loops only");
            tcf_center(88,s->keep_blank?"4/4 and song order":"Song unchanged");
            char edits[]="Keep 0 edits, no FX";
            unsigned count=tcf_edit_count();
            edits[5]=(char)('0'+count);
            tcf_center(121,count==1?"Keep 1 edit, no FX":count?edits:"No FX edits");
            tcf_center(154,"Exit and autosave");
            const uint8_t *font=tcf_font(0);
            unsigned w=tcf_width(font,"SAVE",4)+8;
            tcf_frame(228-w,188,w,font[3]+8,tcf_control_fill(TC_CONTROL_FRAME+9));
            tcf_text(228-w/2,192,0,"SAVE",4);
            tcf_text(228-tcf_width(font,"Keep",4)/2,216,0,"Keep",4);
        }
        tcf_choice(0,"Back");
    } else if (tcf.view==TCF_MENU) {
        static const char *options[]={"Retry this step","Previous step","Next step","Restart lesson","Lessons","Just play","Keep music"};
        tcf_center(30,"Lesson menu"); tcf_select_hint(66);
        tcf_center(110,options[tcf.menu]); tcf_choice(0,"Back"); tcf_choice(1,"Choose");
        if (tcf.error) tcf_center(165,"Stop music. Release keys.");
        else if (tcf.storage_error) tcf_center(165,"Progress was not saved.");
    }
    return 1;
}
