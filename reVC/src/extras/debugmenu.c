//+ rouz edit (ChatGPT)
#include "common.h"
#ifdef DEBUGMENU
#include "RwHelper.h"
#include "Pad.h"
#include "ControllerConfig.h"
#include "Timer.h"
#include "rtcharse.h"
#include "re3_inttypes.h"
#include "debugmenu.h"

#ifdef _WIN32
#undef snprintf // rouz edit (Claude): rouziclib defines it in C
#define snprintf _snprintf

#define strdup _strdup
#endif

// Font stuff
typedef struct Pt // rouz edit (Claude)
{
	int x, y;
} Pt; // rouz edit (Claude)

enum MenuFontStyle
{
	MENUFONT_NORMAL,
	MENUFONT_SEL_ACTIVE,
	MENUFONT_SEL_INACTIVE,
	MENUFONT_MOUSE
};

static RtCharset *fontStyles[4]; // rouz edit (Claude)
static RtCharsetDesc fontDesc; // rouz edit (Claude)
static int fontscale = 1;	// not supported right now

//+ rouz edit (Claude)
// Everything below is private to the debug menu
static Pt fontGetStringSize(const char *s);
static Pt fontPrint(const char *s, float x, float y, int style);
static int fontGetLen(int len);
static void createMenuFont(void);
static void destroyMenuFont(void);
//- rouz edit (Claude)

Pt
fontGetStringSize(const char *s)
{
	Pt sz = { 0, 0 };
	int x;
	char c;
	sz.y = fontDesc.height*fontscale;	// always assume one line;
	x = 0;
	while((c = *s++)){ // rouz edit (Claude)
		if(c == '\n'){
			sz.y += fontDesc.height*fontscale;
			if(x > sz.x)
				sz.x = x;
			x = 0;
		}else
			x += fontDesc.width*fontscale;
	}
	if(x > sz.x)
		sz.x = x;
	return sz;
}

Pt
fontPrint(const char *s, float x, float y, int style)
{
	RtCharsetPrintBuffered(fontStyles[style], s, x, y, false);
	return fontGetStringSize(s);
}

int
fontGetLen(int len)
{
	return len*fontDesc.width*fontscale;
}


void
createMenuFont(void)
{
	OpenCharsetSafe();

	RwRGBA fg_normal = { 255, 255, 255, 255 };
	RwRGBA bg_normal = { 255, 255, 255, 0 };
	fontStyles[MENUFONT_NORMAL] = RtCharsetCreate(&fg_normal, &bg_normal);
	assert(fontStyles[MENUFONT_NORMAL]);

	RwRGBA fg_sel_active = { 200, 200, 200, 255 };
	RwRGBA bg_sel_active = { 132, 132, 132, 255 };
	fontStyles[MENUFONT_SEL_ACTIVE] = RtCharsetCreate(&fg_sel_active, &bg_sel_active);
	assert(fontStyles[MENUFONT_SEL_ACTIVE]);

	RwRGBA fg_sel_inactive = { 200, 200, 200, 255 };
	RwRGBA bg_sel_inactive = { 200, 200, 200, 0 };
	fontStyles[MENUFONT_SEL_INACTIVE] = RtCharsetCreate(&fg_sel_inactive, &bg_sel_inactive);
	assert(fontStyles[MENUFONT_SEL_INACTIVE]);

	RwRGBA fg_mouse = { 255, 255, 255, 255 };
	RwRGBA bg_mouse = { 132, 132, 132, 255 };
	fontStyles[MENUFONT_MOUSE] = RtCharsetCreate(&fg_mouse, &bg_mouse);
	assert(fontStyles[MENUFONT_MOUSE]);

	RtCharsetGetDesc(fontStyles[MENUFONT_NORMAL], &fontDesc);
}

void
destroyMenuFont(void)
{
	RtCharsetDestroy(fontStyles[MENUFONT_NORMAL]);
	fontStyles[MENUFONT_NORMAL] = nil;
	RtCharsetDestroy(fontStyles[MENUFONT_SEL_ACTIVE]);
	fontStyles[MENUFONT_SEL_ACTIVE] = nil;
	RtCharsetDestroy(fontStyles[MENUFONT_SEL_INACTIVE]);
	fontStyles[MENUFONT_SEL_INACTIVE] = nil;
	RtCharsetDestroy(fontStyles[MENUFONT_MOUSE]);
	fontStyles[MENUFONT_MOUSE] = nil;
}






enum EntryType
{
	MENUEMPTY = 0,
	MENUSUB,
	MENUVAR,

	MENUVAR_INT,
	MENUVAR_FLOAT,
	MENUVAR_CMD,

	MENUSCROLL	// dummy
};

//+ rouz edit (Claude)
// The C++ classes are structs with their base as the first member, the virtual methods are function pointers in MenuEntry_Var
typedef struct MenuEntry_Var MenuEntry_Var;

struct Menu
{
	Menu *parent;
	RwRect r;
	MenuEntry *entries;
	int numEntries;
	int maxNameWidth, maxValWidth;

	bool isScrollingUp, isScrollingDown;
	int scrollStart;
	int numVisible;
	RwRect scrollUpR, scrollDownR;

	int selection;
	MenuEntry *selectedEntry;	// updated by update
};

typedef struct MenuEntry_Sub
{
	MenuEntry base;
	Menu *submenu;
} MenuEntry_Sub;

struct MenuEntry_Var
{
	MenuEntry base;
	int maxvallen;
	int vartype;
	bool wrapAround;

	void (*processInput)(MenuEntry_Var *self, bool mouseOver, bool selected);
	void (*getValStr)(MenuEntry_Var *self, char *str, int len);
	void (*setStrings)(MenuEntry_Var *self, const char **strings);	// MenuEntry_Int types only
};

#define INTTYPES \
	X(Int8, int8, 4, "%4" PRId8) \
	X(Int16, int16, 6, "%6" PRId16) \
	X(Int32, int32, 11, "%11" PRId32) \
	X(Int64, int64, 21, "%21" PRId64) \
	X(UInt8, uint8, 4, "%4" PRIu8) \
	X(UInt16, uint16, 6, "%6" PRIu16) \
	X(UInt32, uint32, 11, "%11" PRIu32) \
	X(UInt64, uint64, 21, "%21" PRIu64)
#define FLOATTYPES \
	X(Float32, float, 11, "%11.3f") \
	X(Float64, double, 11, "%11.3lf")

#define X(NAME, TYPE, MAXLEN, FMT) \
typedef struct MenuEntry_##NAME \
{ \
	MenuEntry_Var var; \
	TYPE *variable; \
	TYPE lowerBound, upperBound; \
	TYPE step; \
	TriggerFunc triggerFunc; \
	const char *fmt; \
	const char **strings; \
} MenuEntry_##NAME;
INTTYPES
#undef X

#define X(NAME, TYPE, MAXLEN, FMT) \
typedef struct MenuEntry_##NAME \
{ \
	MenuEntry_Var var; \
	TYPE *variable; \
	TYPE lowerBound, upperBound; \
	TYPE step; \
	TriggerFunc triggerFunc; \
	const char *fmt; \
} MenuEntry_##NAME;
FLOATTYPES
#undef X

typedef struct MenuEntry_Cmd
{
	MenuEntry_Var var;
	TriggerFunc triggerFunc;
} MenuEntry_Cmd;

static Menu *findMenu(const char *name);
//- rouz edit (Claude)

#define MUHKEYS \
	X(leftjustdown, rsLEFT) \
	X(rightjustdown, rsRIGHT) \
	X(upjustdown, rsUP) \
	X(downjustdown, rsDOWN) \
	X(pgupjustdown, rsPGUP) \
	X(pgdnjustdown, rsPGDN)

#define MUHBUTTONS \
	X(button1justdown, 1) \
	X(button2justdown, 2) \
	X(button3justdown, 3)

#define REPEATDELAY 700
#define REPEATINTERVAL 50
#define X(var, keycode) static int var;
MUHKEYS
#undef X
static int downtime;
static int repeattime;
static int lastkeydown;
static int *keyptr;

static int buttondown[3];
static int lastbuttondown;
static int *buttonptr;
static int button1justdown, button2justdown, button3justdown;
static float mouseX, mouseY;

static int menuOn;
static int menuInitialized;
static int screenWidth, screenHeight;
static RwRaster *cursor, *arrow;

static int firstBorder = 10;
static int topBorder = 40;	//10;
static int leading = 4;
static int gap = 10;
static int minwidth = 100;

static void drawMouse(void); // rouz edit (Claude)
static void drawArrow(RwRect r, int direction, int style); // rouz edit (Claude)

//+ rouz edit (Claude)
static Menu toplevel;
static Menu *activeMenu = &toplevel;
static Menu *deepestMenu = &toplevel;
static Menu *mouseOverMenu;
static MenuEntry *mouseOverEntry;
static MenuEntry scrollUpEntry = { MENUEMPTY, "SCROLLUP" }, scrollDownEntry = { MENUEMPTY, "SCROLLDOWN" };	// dummies
//- rouz edit (Claude)


#define KEYJUSTDOWN(k) Input_GetIsKeyboardKeyJustDown((RsKeyCodes)k) // rouz edit (ChatGPT)
#define KEYDOWN(k) Input_GetIsKeyboardKeyDown((RsKeyCodes)k) // rouz edit (ChatGPT)
#define CTRLJUSTDOWN(key) \
	       ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYJUSTDOWN((RsKeyCodes)key) || \
	        (KEYJUSTDOWN(rsLCTRL) || KEYJUSTDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))
#define CTRLDOWN(key) ((KEYDOWN(rsLCTRL) || KEYDOWN(rsRCTRL)) && KEYDOWN((RsKeyCodes)key))


static bool // rouz edit (Claude)
isMouseInRect(RwRect r)
{
	return (mouseX >= r.x && mouseX < r.x+r.w &&
		mouseY >= r.y && mouseY < r.y+r.h);
}

//+ rouz edit (Claude)
/*
 * MenuEntry
 */

static void
MenuEntry_Init(MenuEntry *e, const char *name)
{
	e->type = MENUEMPTY;
	e->name = strdup(name);
	e->next = nil;
	e->menu = nil;
}

static void
MenuEntry_Sub_Init(MenuEntry_Sub *e, const char *name, Menu *menu)
{
	MenuEntry_Init(&e->base, name);
	e->base.type = MENUSUB;
	e->submenu = menu;
}

static void
MenuEntry_Var_Init(MenuEntry_Var *e, const char *name, int vartype)
{
	MenuEntry_Init(&e->base, name);
	e->base.type = MENUVAR;
	e->vartype = vartype;
	e->maxvallen = 0;
	e->wrapAround = false;
	e->processInput = nil;
	e->getValStr = nil;
	e->setStrings = nil;
}

/*
 * *****************************
 * MenuEntry_Int
 * *****************************
 */

#define X(NAME, TYPE, MAXLEN, FMT) \
static int \
MenuEntry_##NAME##_findStringLen(MenuEntry_##NAME *self){ \
	TYPE i; \
	int len, maxlen = 0; \
	for(i = self->lowerBound; i <= self->upperBound; i++){ \
		len = strlen(self->strings[i-self->lowerBound]); \
		if(len > maxlen) \
			maxlen = len; \
	} \
	return maxlen; \
} \
static void \
MenuEntry_##NAME##_processInput(MenuEntry_Var *var, bool mouseOver, bool selected) \
{ \
	MenuEntry_##NAME *self = (MenuEntry_##NAME*)var; \
	TYPE v, oldv; \
	int overflow = 0; \
	int underflow = 0; \
 \
	v = *self->variable; \
	oldv = v; \
 \
	if((selected && leftjustdown) || (mouseOver && button3justdown)){ \
		v -= self->step; \
		if(v > oldv) \
			underflow = 1; \
	} \
	if((selected && rightjustdown) || (mouseOver && button1justdown)){ \
		v += self->step; \
		if(v < oldv) \
			overflow = 1; \
	} \
	if(self->var.wrapAround){ \
		if(v > self->upperBound || overflow) v = self->lowerBound; \
		if(v < self->lowerBound || underflow) v = self->upperBound; \
	}else{ \
		if(v > self->upperBound || overflow) v = self->upperBound; \
		if(v < self->lowerBound || underflow) v = self->lowerBound; \
	} \
 \
	*self->variable = v; \
	if(oldv != v && self->triggerFunc) \
		self->triggerFunc(); \
} \
static void \
MenuEntry_##NAME##_getValStr(MenuEntry_Var *var, char *str, int len) \
{ \
	MenuEntry_##NAME *self = (MenuEntry_##NAME*)var; \
	static char tmp[20]; \
	if(self->strings){ \
		snprintf(tmp, 20, "%%%ds", self->var.maxvallen); \
		if(*self->variable < self->lowerBound || *self->variable > self->upperBound){ \
			snprintf(str, len, "ERROR"); \
			return; \
		} \
		snprintf(str, len, tmp, self->strings[*self->variable-self->lowerBound]); \
	}else \
		snprintf(str, len, self->fmt, *self->variable); \
} \
static void \
MenuEntry_##NAME##_setStrings(MenuEntry_Var *var, const char **strings) \
{ \
	MenuEntry_##NAME *self = (MenuEntry_##NAME*)var; \
	self->strings = strings; \
	if(self->strings) \
		self->var.maxvallen = MenuEntry_##NAME##_findStringLen(self); \
} \
static void \
MenuEntry_##NAME##_Init(MenuEntry_##NAME *self, const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound, const char **strings) \
{ \
	MenuEntry_Var_Init(&self->var, name, MENUVAR_INT); \
	self->var.processInput = MenuEntry_##NAME##_processInput; \
	self->var.getValStr = MenuEntry_##NAME##_getValStr; \
	self->var.setStrings = MenuEntry_##NAME##_setStrings; \
	self->variable = ptr; \
	self->step = step; \
	self->lowerBound = lowerBound; \
	self->upperBound = upperBound; \
	self->triggerFunc = triggerFunc; \
	self->var.maxvallen = MAXLEN; \
	self->fmt = FMT; \
	MenuEntry_##NAME##_setStrings(&self->var, strings); \
}
INTTYPES
#undef X

/*
 * *****************************
 * MenuEntry_Float
 * *****************************
 */

#define X(NAME, TYPE, MAXLEN, FMT) \
static void \
MenuEntry_##NAME##_getValStr(MenuEntry_Var *var, char *str, int len) \
{ \
	MenuEntry_##NAME *self = (MenuEntry_##NAME*)var; \
	snprintf(str, len, self->fmt, *self->variable); \
} \
static void \
MenuEntry_##NAME##_processInput(MenuEntry_Var *var, bool mouseOver, bool selected) \
{ \
	MenuEntry_##NAME *self = (MenuEntry_##NAME*)var; \
	float v, oldv; \
	int overflow = 0; \
	int underflow = 0; \
 \
	v = *self->variable; \
	oldv = v; \
 \
	if((selected && leftjustdown) || (mouseOver && button3justdown)){ \
		v -= self->step; \
		if(v > oldv) \
			underflow = 1; \
	} \
	if((selected && rightjustdown) || (mouseOver && button1justdown)){ \
		v += self->step; \
		if(v < oldv) \
			overflow = 1; \
	} \
	if(self->var.wrapAround){ \
		if(v > self->upperBound || overflow) v = self->lowerBound; \
		if(v < self->lowerBound || underflow) v = self->upperBound; \
	}else{ \
		if(v > self->upperBound || overflow) v = self->upperBound; \
		if(v < self->lowerBound || underflow) v = self->lowerBound; \
	} \
 \
	*self->variable = v; \
	if(oldv != v && self->triggerFunc) \
		self->triggerFunc(); \
} \
static void \
MenuEntry_##NAME##_Init(MenuEntry_##NAME *self, const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound) \
{ \
	MenuEntry_Var_Init(&self->var, name, MENUVAR_FLOAT); \
	self->var.processInput = MenuEntry_##NAME##_processInput; \
	self->var.getValStr = MenuEntry_##NAME##_getValStr; \
	self->variable = ptr; \
	self->step = step; \
	self->lowerBound = lowerBound; \
	self->upperBound = upperBound; \
	self->triggerFunc = triggerFunc; \
	self->var.maxvallen = MAXLEN; \
	self->fmt = FMT; \
}

FLOATTYPES
#undef X

/*
 * *****************************
 * MenuEntry_Cmd
 * *****************************
 */

static void
MenuEntry_Cmd_processInput(MenuEntry_Var *var, bool mouseOver, bool selected)
{
	MenuEntry_Cmd *self = (MenuEntry_Cmd*)var;
	// Don't execute on button3
	if(self->triggerFunc && ((selected && (leftjustdown || rightjustdown)) || (mouseOver && button1justdown)))
		self->triggerFunc();
}

static void
MenuEntry_Cmd_getValStr(MenuEntry_Var *var, char *str, int len)
{
	strncpy(str, "<", len);
}

static void
MenuEntry_Cmd_Init(MenuEntry_Cmd *self, const char *name, TriggerFunc triggerFunc)
{
	MenuEntry_Var_Init(&self->var, name, MENUVAR_CMD);
	self->var.processInput = MenuEntry_Cmd_processInput;
	self->var.getValStr = MenuEntry_Cmd_getValStr;
	self->var.maxvallen = 1;
	self->triggerFunc = triggerFunc;
}


/*
 * *****************************
 * Menu
 * *****************************
 */

static void
Menu_scroll(Menu *menu, int off) {
	if(menu->isScrollingUp && off < 0)
		menu->scrollStart += off;
	if(menu->isScrollingDown && off > 0)
		menu->scrollStart += off;
	if(menu->scrollStart < 0) menu->scrollStart = 0;
	if(menu->scrollStart > menu->numEntries-menu->numVisible) menu->scrollStart = menu->numEntries-menu->numVisible;
}

static void
Menu_changeSelection(Menu *menu, int newsel){
	menu->selection = newsel;
	if(menu->selection < 0) menu->selection = 0;
	if(menu->selection >= menu->numEntries) menu->selection = menu->numEntries-1;
	if(menu->selection < menu->scrollStart) menu->scrollStart = menu->selection;
	if(menu->selection >= menu->scrollStart+menu->numVisible) menu->scrollStart = menu->selection-menu->numVisible+1;
}

static void
Menu_changeSelectionEntry(Menu *menu, MenuEntry *sel)
{
	MenuEntry *e;
	int i = 0;
	for(e = menu->entries; e; e = e->next){
		if(e == sel){
			menu->selection = i;
			menu->selectedEntry = sel;
			break;
		}
		i++;
	}
}



static MenuEntry*
Menu_findEntry(Menu *menu, const char *entryname)
{
	MenuEntry *m;
	for(m = menu->entries; m; m = m->next)
		if(strcmp(entryname, m->name) == 0)
			return m;
	return nil;
}

static void
Menu_insertEntrySorted(Menu *menu, MenuEntry *entry)
{
	MenuEntry **mp;
	int cmp;
	for(mp = &menu->entries; *mp; mp = &(*mp)->next){
		cmp = strcmp(entry->name, (*mp)->name);
		if(cmp == 0)
			return;
		if(cmp < 0)
			break;
	}
	entry->next = *mp;
	*mp = entry;
	entry->menu = menu;
	menu->numEntries++;
}

static void
Menu_appendEntry(Menu *menu, MenuEntry *entry)
{
	MenuEntry **mp;
	for(mp = &menu->entries; *mp; mp = &(*mp)->next);
	entry->next = *mp;
	*mp = entry;
	entry->menu = menu;
	menu->numEntries++;
}

static void
Menu_update(Menu *menu)
{
	int i;
	int x, y;
	Pt sz;
	MenuEntry *e;
	int onscreen;
	x = menu->r.x;
	y = menu->r.y + 18;
	int end = menu->r.y+menu->r.h - 18;
	menu->numVisible = 0;

	deepestMenu = menu;

	int bottomy = end;
	onscreen = 1;
	i = 0;
	menu->maxNameWidth = 0;
	menu->maxValWidth = 0;
	menu->isScrollingUp = menu->scrollStart > 0;
	menu->isScrollingDown = false;
	menu->selectedEntry = nil;
	for(e = menu->entries; e; e = e->next){
		sz = fontGetStringSize(e->name);
		e->r.x = x;
		e->r.y = y;
		e->r.w = sz.x;
		e->r.h = sz.y;

		if(i == menu->selection)
			menu->selectedEntry = e;

		if(i >= menu->scrollStart)
			y += sz.y + leading*fontscale;
		if(y >= end){
			menu->isScrollingDown = true;
			onscreen = 0;
		}else
			bottomy = y;
		if(i >= menu->scrollStart && onscreen)
			menu->numVisible++;

		if(e->type == MENUVAR){
			int valwidth = fontGetLen(((MenuEntry_Var*)e)->maxvallen);
			if(valwidth > menu->maxValWidth)
				menu->maxValWidth = valwidth;
		}
		if(e->r.w > menu->maxNameWidth)
			menu->maxNameWidth = e->r.w;
		i++;
	}
	if(menu->r.w < menu->maxNameWidth + menu->maxValWidth + gap*fontscale)
		menu->r.w = menu->maxNameWidth + menu->maxValWidth + gap*fontscale;

	menu->scrollUpR = menu->r;
	menu->scrollUpR.h = 16;
	menu->scrollDownR = menu->scrollUpR;
	menu->scrollDownR.y = bottomy;

	// Update active submenu
	if(menu->selectedEntry && menu->selectedEntry->type == MENUSUB){
		Menu *submenu = ((MenuEntry_Sub*)menu->selectedEntry)->submenu;
		submenu->r.x = menu->r.x+menu->r.w + 10;
		submenu->r.y = menu->r.y;
		submenu->r.w = minwidth;	// update menu will expand
		submenu->r.h = menu->r.h;
		Menu_update(submenu);
	}
}

static void
Menu_draw(Menu *menu)
{
	static char val[100];
	int i;
	MenuEntry *e;
	i = 0;
	for(e = menu->entries; e; e = e->next){
		if(i >= menu->scrollStart+menu->numVisible)
			break;
		if(i >= menu->scrollStart){
			int style = MENUFONT_NORMAL;
			if(i == menu->selection)
				style = menu == activeMenu ? MENUFONT_SEL_ACTIVE : MENUFONT_SEL_INACTIVE;
			if(style != MENUFONT_SEL_ACTIVE && e == mouseOverEntry)
				style = MENUFONT_MOUSE;
			fontPrint(e->name, e->r.x, e->r.y, style);
			if(e->type == MENUVAR){
				MenuEntry_Var *ev = (MenuEntry_Var*)e;
				int valw = fontGetLen(ev->maxvallen);
				ev->getValStr(ev, val, 100);
				fontPrint(val, e->r.x+menu->r.w-valw, e->r.y, style);
			}
		}
		i++;
	}

	if(menu->isScrollingUp)
		drawArrow(menu->scrollUpR, -1, isMouseInRect(menu->scrollUpR));
	if(menu->isScrollingDown)
		drawArrow(menu->scrollDownR, 1, isMouseInRect(menu->scrollDownR));

	if(menu->selectedEntry && menu->selectedEntry->type == MENUSUB)
		Menu_draw(((MenuEntry_Sub*)menu->selectedEntry)->submenu);
}

// Was the Menu destructor: frees the entries, their names and the submenus, then zeroes the menu
static void
Menu_Destroy(Menu *menu)
{
	MenuEntry *e, *next;
	for(e = menu->entries; e; e = next){
		next = e->next;
		if(e->type == MENUSUB){
			MenuEntry_Sub *es = (MenuEntry_Sub*)e;
			if(es->submenu){
				Menu_Destroy(es->submenu);
				free(es->submenu);
				es->submenu = nil;
			}
		}
		free((void*)e->name);
		free(e);
	}
	memset(menu, 0, sizeof(Menu));
}

static Menu*
findMenu(const char *name)
{
	Menu *m;
	MenuEntry *e;
	char *tmppath = make_string_copy(name); // char *tmppath = strdup(name); rouz edit
	char *next, *curname;

	curname = tmppath;
	next = curname;

	m = &toplevel;
	while(*next){
		curname = next;
		while(*next){
			if(*next == '|'){
				*next++ = '\0';
				break;
			}
			next++;
		}
		e = Menu_findEntry(m, curname);
		if(e){
			// return an error if the entry exists but isn't a menu
			if(e->type != MENUSUB){
				free(tmppath);
				return nil;
			}
			m = ((MenuEntry_Sub*)e)->submenu;
		}else{
			// Create submenus that don't exist yet
			Menu *submenu = (Menu*)calloc(1, sizeof(Menu));
			assert(submenu);
			submenu->parent = m;
			MenuEntry_Sub *me = (MenuEntry_Sub*)malloc(sizeof(MenuEntry_Sub));
			assert(me);
			MenuEntry_Sub_Init(me, curname, submenu);
			// Don't sort submenus outside the toplevel menu
			if(m == &toplevel)
				Menu_insertEntrySorted(m, &me->base);
			else
				Menu_appendEntry(m, &me->base);
			m = submenu;
		}
	}

	free(tmppath);
	return m;
}
//- rouz edit (Claude)

/*
 * ****************
 * debug menu
 * ****************
 */

static uint8 cursorPx[] = {
#include "cursor.inc"
};

static uint8 arrowPx[] = {
#include "arrow.inc"
};

void
DebugMenuInit(void)
{
	createMenuFont();

	RwInt32 w, h, d, flags;
	RwImage *img = RwImageCreate(16, 16, 32);
	assert(img);
	RwImageSetPixels(img, cursorPx);
	RwImageSetStride(img, RwImageGetWidth(img)*4);
	RwImageFindRasterFormat(img, rwRASTERTYPETEXTURE, &w, &h, &d, &flags);
	cursor = RwRasterCreate(w, h, d, flags);
	cursor = RwRasterSetFromImage(cursor, img);
	assert(cursor);
	RwImageDestroy(img);

	img = RwImageCreate(32, 16, 32);
	assert(img);
	RwImageSetPixels(img, arrowPx);
	RwImageSetStride(img, RwImageGetWidth(img)*4);
	RwImageFindRasterFormat(img, rwRASTERTYPETEXTURE, &w, &h, &d, &flags);
	arrow = RwRasterCreate(w, h, d, flags);
	arrow = RwRasterSetFromImage(arrow, img);
	assert(arrow);
	RwImageDestroy(img);


	menuInitialized = true;
}

void
DebugMenuShutdown(void)
{
	if(menuInitialized){
		destroyMenuFont();
		RwRasterDestroy(cursor);
		cursor = nil;
		RwRasterDestroy(arrow);
		arrow = nil;

		Menu_Destroy(&toplevel); // rouz edit (Claude): also zeroes it, as the C++ reconstruction did

		activeMenu = &toplevel;
		deepestMenu = &toplevel;
		mouseOverMenu = nil;
		mouseOverEntry = nil;
	}
	menuInitialized = false;
}

static void // rouz edit (Claude)
processInput(void)
{
	int shift = KEYDOWN(rsRSHIFT) || KEYDOWN(rsLSHIFT);
#define X(var, keycode) var = KEYJUSTDOWN(keycode);
	MUHKEYS
#undef X

	// Implement auto-repeat
#define X(var, keycode) \
	if(var){ \
		repeattime = downtime = (*Timer_GetTimeInMilliseconds()); \
		lastkeydown = keycode; \
		keyptr = &var; \
	}
	MUHKEYS
#undef X
	if(lastkeydown){
		if(KEYDOWN(lastkeydown)){
			int curtime = (*Timer_GetTimeInMilliseconds());
			if(curtime - downtime > REPEATDELAY){
				if(curtime - repeattime > REPEATINTERVAL){
					repeattime = curtime;
					*keyptr = 1;
				}
			}
		}else{
			lastkeydown = 0;
		}
	}

	// Also for mouse buttons
#define X(var, num)							  \
	if(var){							  \
		repeattime = downtime = (*Timer_GetTimeInMilliseconds());	  \
		lastbuttondown = num;					  \
		buttonptr = &var;					  \
	}
	MUHBUTTONS
#undef X
	if(lastbuttondown){
		if(buttondown[lastbuttondown-1]){
			int curtime = (*Timer_GetTimeInMilliseconds());
			if(curtime - downtime > REPEATDELAY){
				if(curtime - repeattime > REPEATINTERVAL){
					repeattime = curtime;
					*buttonptr = 1;
				}
			}
		}else{
			lastbuttondown = 0;
		}
	}

	// Walk through all visible menus and figure out which one the mouse is over
	mouseOverMenu = nil;
	mouseOverEntry = nil;
	Menu *menu;
	for(menu = deepestMenu; menu; menu = menu->parent)
		if(isMouseInRect(menu->r)){
			mouseOverMenu = menu;
			break;
		}
	if(mouseOverMenu){
		// Walk all visibile entries and figure out which one the mouse is over
		MenuEntry *e;
		int i = 0;
		for(e = mouseOverMenu->entries; e; e = e->next){
			if(i >= mouseOverMenu->scrollStart+mouseOverMenu->numVisible)
				break;
			if(i >= mouseOverMenu->scrollStart){
				RwRect r = e->r;
				r.w = mouseOverMenu->r.w;	// span the whole menu
				if(isMouseInRect(r)){
					mouseOverEntry = e;
					break;
				}
			}
			i++;
		}
		if(mouseOverMenu->isScrollingUp && isMouseInRect(mouseOverMenu->scrollUpR)){
			mouseOverEntry = &scrollUpEntry;
			mouseOverEntry->r = mouseOverMenu->scrollUpR;
			mouseOverEntry->menu = mouseOverMenu;
			mouseOverEntry->type = MENUSCROLL;
		}
		if(mouseOverMenu->isScrollingDown && isMouseInRect(mouseOverMenu->scrollDownR)){
			mouseOverEntry = &scrollDownEntry;
			mouseOverEntry->r = mouseOverMenu->scrollDownR;
			mouseOverEntry->menu = mouseOverMenu;
			mouseOverEntry->type = MENUSCROLL;
		}
	}

	if(pgupjustdown)
		Menu_scroll(activeMenu, shift ? -5 : -1);
	if(pgdnjustdown)
		Menu_scroll(activeMenu, shift ? 5 : 1);
	if(downjustdown)
		Menu_changeSelection(activeMenu, activeMenu->selection + (shift ? 5 : 1));
	if(upjustdown)
		Menu_changeSelection(activeMenu, activeMenu->selection - (shift ? 5 : 1));

	if(Input_newMouseState.WHEELUP){ // rouz edit (ChatGPT)
		if(mouseOverMenu)
			activeMenu = mouseOverMenu;
		Menu_scroll(activeMenu, shift ? -5 : -1);
	}
	if(Input_newMouseState.WHEELDN){ // rouz edit (ChatGPT)
		if(mouseOverMenu)
			activeMenu = mouseOverMenu;
		Menu_scroll(activeMenu, shift ? 5 : 1);
	}

	if(mouseOverEntry == &scrollUpEntry){
		if(button1justdown){
			activeMenu = mouseOverEntry->menu;
			Menu_scroll(activeMenu, shift ? -5 : -1);
		}
	}
	if(mouseOverEntry == &scrollDownEntry){
		if(button1justdown){
			activeMenu = mouseOverEntry->menu;
			Menu_scroll(activeMenu, shift ? 5 : 1);
		}
	}

	// Have to call this before processInput below because menu entry can change
	if((button1justdown || button3justdown) && mouseOverEntry){
		activeMenu = mouseOverEntry->menu;
		Menu_changeSelectionEntry(activeMenu, mouseOverEntry);
	}
	if(KEYJUSTDOWN(rsENTER)){
		if(activeMenu->selectedEntry && activeMenu->selectedEntry->type == MENUSUB)
			activeMenu = ((MenuEntry_Sub*)activeMenu->selectedEntry)->submenu;
	}else if(KEYJUSTDOWN(rsBACKSP)){
		if(activeMenu->parent)
			activeMenu = activeMenu->parent;
	}else{
		if(mouseOverEntry && mouseOverEntry->type == MENUVAR)
			((MenuEntry_Var*)mouseOverEntry)->processInput((MenuEntry_Var*)mouseOverEntry, true, mouseOverEntry == activeMenu->selectedEntry); // rouz edit (Claude)
		if(activeMenu->selectedEntry && activeMenu->selectedEntry->type == MENUVAR &&
		   mouseOverEntry != activeMenu->selectedEntry)
			((MenuEntry_Var*)activeMenu->selectedEntry)->processInput((MenuEntry_Var*)activeMenu->selectedEntry, false, true); // rouz edit (Claude)
	}
}

static void // rouz edit (Claude)
updateMouse(void)
{
	CPad *pad = Pad_GetPad(0); // rouz edit (Claude)
	int dirX = 1;
	int dirY = 1;

	if(MousePointerStateHelper.bInvertHorizontally) dirX = -1;
	if(MousePointerStateHelper.bInvertVertically) dirY = -1;

	mouseX += Input_newMouseState.x*dirX; // rouz edit (ChatGPT)
	mouseY += Input_newMouseState.y*dirY; // rouz edit (ChatGPT)

	if(mouseX < 0.0f) mouseX = 0.0f;
	if(mouseY < 0.0f) mouseY = 0.0f;
	if(mouseX >= screenWidth) mouseX = screenWidth;
	if(mouseY >= screenHeight) mouseY = screenHeight;

	button1justdown = Input_newMouseState.LMB && !Input_oldMouseState.LMB; // rouz edit (ChatGPT)
	button2justdown = Input_newMouseState.MMB && !Input_oldMouseState.MMB; // rouz edit (ChatGPT)
	button3justdown = Input_newMouseState.RMB && !Input_oldMouseState.RMB; // rouz edit (ChatGPT)
	buttondown[0] = Input_newMouseState.LMB; // rouz edit (ChatGPT)
	buttondown[1] = Input_newMouseState.MMB; // rouz edit (ChatGPT)
	buttondown[2] = Input_newMouseState.RMB; // rouz edit (ChatGPT)

	// Zero the mouse position so the camera won't move
	Input_newMouseState.x = 0.0f; // rouz edit (ChatGPT)
	Input_newMouseState.y = 0.0f; // rouz edit (ChatGPT)
}

void
DebugMenuProcess(void)
{
	// We only process some input here

	CPad *pad = Pad_GetPad(0); // rouz edit (Claude)
	if(CTRLJUSTDOWN('M'))
		menuOn = !menuOn;
	if(!menuOn)
		return;

	pad->DisablePlayerControls = 1;
	// TODO: this could happen earlier
	if(!menuInitialized)
		DebugMenuInit();
	updateMouse();

}

void
DebugMenuRender(void)
{
	if(!menuOn)
		return;

	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

	RwCamera *cam = RwCameraGetCurrentCamera();
	screenWidth = RwRasterGetWidth(RwCameraGetRaster(cam));
	screenHeight = RwRasterGetHeight(RwCameraGetRaster(cam));

//	if(screenHeight > 1080)
//		fontscale = 2;
//	else
		fontscale = 1;

	Pt sz;
	sz = fontPrint("Debug Menu", firstBorder*fontscale+30, topBorder, 0);

	toplevel.r.x = firstBorder*fontscale;
	toplevel.r.y = topBorder + sz.y + 10;
	toplevel.r.w = minwidth;	// update menu will expand
	toplevel.r.h = screenHeight - 10 - toplevel.r.y;
	Menu_update(&toplevel); // rouz edit (Claude)
	Menu_draw(&toplevel); // rouz edit (Claude)
	processInput();
	RtCharsetBufferFlush();

	drawMouse();
}



static void // rouz edit (Claude)
drawArrow(RwRect r, int direction, int style)
{
	static RwImVertexIndex indices[] = { 0, 1, 2, 2, 1, 3 };
	static RwIm2DVertex arrowVerts[4];

	RwCamera *cam = RwCameraGetCurrentCamera();
	float recipz = 1.0f/RwCameraGetNearClipPlane(cam);

	int width = RwRasterGetWidth(arrow);
	int height = RwRasterGetHeight(arrow);

	int left = r.x + (r.w - width)/2;
	int right = left + width;
	int top = r.y;
	int bottom = r.y+r.h;

	float umin = HALFPX / width;
	float vmin = HALFPX / height;
	float umax = (width + HALFPX) / width;
	float vmax = (height + HALFPX) / height;
	if(direction < 0){
		vmin = (height - HALFPX) / height;
		vmax = -HALFPX / height;
	}

	if(style){
		RwIm2DVertexSetScreenX(&arrowVerts[0], r.x);
		RwIm2DVertexSetScreenY(&arrowVerts[0], r.y-1);
		RwIm2DVertexSetScreenZ(&arrowVerts[0], RwIm2DGetNearScreenZ());
		RwIm2DVertexSetCameraZ(&arrowVerts[0], RwCameraGetNearClipPlane(cam));
		RwIm2DVertexSetRecipCameraZ(&arrowVerts[0], recipz);
		RwIm2DVertexSetIntRGBA(&arrowVerts[0], 132, 132, 132, 255);

		RwIm2DVertexSetScreenX(&arrowVerts[1], r.x+r.w);
		RwIm2DVertexSetScreenY(&arrowVerts[1], r.y-1);
		RwIm2DVertexSetScreenZ(&arrowVerts[1], RwIm2DGetNearScreenZ());
		RwIm2DVertexSetCameraZ(&arrowVerts[1], RwCameraGetNearClipPlane(cam));
		RwIm2DVertexSetRecipCameraZ(&arrowVerts[1], recipz);
		RwIm2DVertexSetIntRGBA(&arrowVerts[1], 132, 132, 132, 255);

		RwIm2DVertexSetScreenX(&arrowVerts[2], r.x);
		RwIm2DVertexSetScreenY(&arrowVerts[2], r.y+r.h+1);
		RwIm2DVertexSetScreenZ(&arrowVerts[2], RwIm2DGetNearScreenZ());
		RwIm2DVertexSetCameraZ(&arrowVerts[2], RwCameraGetNearClipPlane(cam));
		RwIm2DVertexSetRecipCameraZ(&arrowVerts[2], recipz);
		RwIm2DVertexSetIntRGBA(&arrowVerts[2], 132, 132, 132, 255);

		RwIm2DVertexSetScreenX(&arrowVerts[3], r.x+r.w);
		RwIm2DVertexSetScreenY(&arrowVerts[3], r.y+r.h+1);
		RwIm2DVertexSetScreenZ(&arrowVerts[3], RwIm2DGetNearScreenZ());
		RwIm2DVertexSetCameraZ(&arrowVerts[3], RwCameraGetNearClipPlane(cam));
		RwIm2DVertexSetRecipCameraZ(&arrowVerts[3], recipz);
		RwIm2DVertexSetIntRGBA(&arrowVerts[3], 132, 132, 132, 255);

		RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
		RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
		RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, arrowVerts, 4, indices, 6);
	}


	RwIm2DVertexSetScreenX(&arrowVerts[0], left);
	RwIm2DVertexSetScreenY(&arrowVerts[0], top);
	RwIm2DVertexSetScreenZ(&arrowVerts[0], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&arrowVerts[0], RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(&arrowVerts[0], recipz);
	RwIm2DVertexSetIntRGBA(&arrowVerts[0], 255, 255, 255, 255);
	RwIm2DVertexSetU(&arrowVerts[0], umin, recipz);
	RwIm2DVertexSetV(&arrowVerts[0], vmin, recipz);

	RwIm2DVertexSetScreenX(&arrowVerts[1], right);
	RwIm2DVertexSetScreenY(&arrowVerts[1], top);
	RwIm2DVertexSetScreenZ(&arrowVerts[1], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&arrowVerts[1], RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(&arrowVerts[1], recipz);
	RwIm2DVertexSetIntRGBA(&arrowVerts[1], 255, 255, 255, 255);
	RwIm2DVertexSetU(&arrowVerts[1], umax, recipz);
	RwIm2DVertexSetV(&arrowVerts[1], vmin, recipz);

	RwIm2DVertexSetScreenX(&arrowVerts[2], left);
	RwIm2DVertexSetScreenY(&arrowVerts[2], bottom);
	RwIm2DVertexSetScreenZ(&arrowVerts[2], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&arrowVerts[2], RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(&arrowVerts[2], recipz);
	RwIm2DVertexSetIntRGBA(&arrowVerts[2], 255, 255, 255, 255);
	RwIm2DVertexSetU(&arrowVerts[2], umin, recipz);
	RwIm2DVertexSetV(&arrowVerts[2], vmax, recipz);

	RwIm2DVertexSetScreenX(&arrowVerts[3], right);
	RwIm2DVertexSetScreenY(&arrowVerts[3], bottom);
	RwIm2DVertexSetScreenZ(&arrowVerts[3], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&arrowVerts[3], RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(&arrowVerts[3], recipz);
	RwIm2DVertexSetIntRGBA(&arrowVerts[3], 255, 255, 255, 255);
	RwIm2DVertexSetU(&arrowVerts[3], umax, recipz);
	RwIm2DVertexSetV(&arrowVerts[3], vmax, recipz);

	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, arrow);
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
	RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, arrowVerts, 4, indices, 6);
}

static void // rouz edit (Claude)
drawMouse(void)
{
	static RwImVertexIndex indices[] = { 0, 1, 2, 2, 1, 3 };
	static RwIm2DVertex vertices[4];
	RwIm2DVertex *vert;
	RwCamera *cam;
	cam = RwCameraGetCurrentCamera();
	float x = mouseX;
	float y = mouseY;
	float w = RwRasterGetWidth(cursor);
	float h = RwRasterGetHeight(cursor);
	float recipz = 1.0f/RwCameraGetNearClipPlane(cam);

	float umin = HALFPX / w;
	float vmin = HALFPX / h;
	float umax = (w + HALFPX) / w;
	float vmax = (h + HALFPX) / h;

	vert = vertices;
	RwIm2DVertexSetScreenX(vert, x);
	RwIm2DVertexSetScreenY(vert, y);
	RwIm2DVertexSetScreenZ(vert, RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(vert, RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(vert, recipz);
	RwIm2DVertexSetIntRGBA(vert, 255, 255, 255, 255);
	RwIm2DVertexSetU(vert, umin, recipz);
	RwIm2DVertexSetV(vert, vmin, recipz);
	vert++;

	RwIm2DVertexSetScreenX(vert, x+w);
	RwIm2DVertexSetScreenY(vert, y);
	RwIm2DVertexSetScreenZ(vert, RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(vert, RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(vert, recipz);
	RwIm2DVertexSetIntRGBA(vert, 255, 255, 255, 255);
	RwIm2DVertexSetU(vert, umax, recipz);
	RwIm2DVertexSetV(vert, vmin, recipz);
	vert++;

	RwIm2DVertexSetScreenX(vert, x);
	RwIm2DVertexSetScreenY(vert, y+h);
	RwIm2DVertexSetScreenZ(vert, RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(vert, RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(vert, recipz);
	RwIm2DVertexSetIntRGBA(vert, 255, 255, 255, 255);
	RwIm2DVertexSetU(vert, umin, recipz);
	RwIm2DVertexSetV(vert, vmax, recipz);
	vert++;

	RwIm2DVertexSetScreenX(vert, x+w);
	RwIm2DVertexSetScreenY(vert, y+h);
	RwIm2DVertexSetScreenZ(vert, RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(vert, RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(vert, recipz);
	RwIm2DVertexSetIntRGBA(vert, 255, 255, 255, 255);
	RwIm2DVertexSetU(vert, umax, recipz);
	RwIm2DVertexSetV(vert, vmax, recipz);
	vert++;

	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, cursor);
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
	RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, vertices, 4, indices, 6);
}




/*
 * Generate interfaces
 */


//+ rouz edit (Claude)
#define X(NAME, TYPE, unused1, unused2) \
MenuEntry* \
DebugMenuAdd##NAME(const char *path, const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound, const char **strings) \
{ \
	Menu *m = findMenu(path); \
	if(m == nil) \
		return nil; \
	MenuEntry_##NAME *entry = (MenuEntry_##NAME*)malloc(sizeof(MenuEntry_##NAME)); \
	assert(entry); \
	MenuEntry_##NAME##_Init(entry, name, ptr, triggerFunc, step, lowerBound, upperBound, strings); \
	Menu_appendEntry(m, &entry->var.base); \
	return &entry->var.base; \
}
INTTYPES
#undef X

#define X(NAME, TYPE, unused1, unused2) \
MenuEntry* \
DebugMenuAdd##NAME(const char *path, const char *name, TYPE *ptr, TriggerFunc triggerFunc, TYPE step, TYPE lowerBound, TYPE upperBound) \
{ \
	Menu *m = findMenu(path); \
	if(m == nil) \
		return nil; \
	MenuEntry_##NAME *entry = (MenuEntry_##NAME*)malloc(sizeof(MenuEntry_##NAME)); \
	assert(entry); \
	MenuEntry_##NAME##_Init(entry, name, ptr, triggerFunc, step, lowerBound, upperBound); \
	Menu_appendEntry(m, &entry->var.base); \
	return &entry->var.base; \
}
FLOATTYPES
#undef X

MenuEntry*
DebugMenuAddCmd(const char *path, const char *name, TriggerFunc triggerFunc)
{
	Menu *m = findMenu(path);
	if(m == nil)
		return nil;
	MenuEntry_Cmd *entry = (MenuEntry_Cmd*)malloc(sizeof(MenuEntry_Cmd));
	assert(entry);
	MenuEntry_Cmd_Init(entry, name, triggerFunc);
	Menu_appendEntry(m, &entry->var.base);
	return &entry->var.base;
}

void
DebugMenuEntrySetWrap(MenuEntry *e, bool wrap)
{
	if(e && e->type == MENUVAR)
		((MenuEntry_Var*)e)->wrapAround = wrap;
}

void
DebugMenuEntrySetStrings(MenuEntry *e, const char **strings)
{
	// Never true as in the C++ code, type is MENUVAR and vartype MENUVAR_INT
	if(e && e->type == MENUVAR_INT)
		((MenuEntry_Var*)e)->setStrings((MenuEntry_Var*)e, strings);
}

void
DebugMenuEntrySetAddress(MenuEntry *e, void *addr)
{
	if(e && e->type == MENUVAR){
		MenuEntry_Var *ev = (MenuEntry_Var*)e;
		// HACK - we know the variable field is at the same address
		// for all int/float classes. let's hope it stays that way.
		// The assignments in the conditions are kept from the C++ code, so the first branch always runs
		if((ev->vartype = MENUVAR_INT))
			((MenuEntry_Int32*)e)->variable = (int32*)addr;
		else if((ev->vartype = MENUVAR_FLOAT))
			((MenuEntry_Float32*)e)->variable = (float*)addr;
	}
}

//+ rouz edit (Claude)
// Boolean helpers, formerly inline C++ functions in debugmenu.h
static const char *DebugMenu_boolstr[] = { "Off", "On" };

MenuEntry*
DebugMenuAddVarBool32(const char *path, const char *name, int32 *ptr, TriggerFunc triggerFunc)
{
	MenuEntry *e = DebugMenuAddInt32(path, name, ptr, triggerFunc, 1, 0, 1, DebugMenu_boolstr);
	DebugMenuEntrySetWrap(e, true);
	return e;
}

MenuEntry*
DebugMenuAddVarBool16(const char *path, const char *name, int16 *ptr, TriggerFunc triggerFunc)
{
	MenuEntry *e = DebugMenuAddInt16(path, name, ptr, triggerFunc, 1, 0, 1, DebugMenu_boolstr);
	DebugMenuEntrySetWrap(e, true);
	return e;
}

MenuEntry*
DebugMenuAddVarBool8(const char *path, const char *name, int8 *ptr, TriggerFunc triggerFunc)
{
	MenuEntry *e = DebugMenuAddInt8(path, name, ptr, triggerFunc, 1, 0, 1, DebugMenu_boolstr);
	DebugMenuEntrySetWrap(e, true);
	return e;
}
//- rouz edit (Claude)
//- rouz edit (Claude)
#endif

//- rouz edit (ChatGPT)
