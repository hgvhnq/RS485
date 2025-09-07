
/**
 * menu.c —— OLED 三页 UI（菜单 / 数据浏览 / 阈值编辑）
 *
 * 修复与新增要点（本版）：
 * 1) 进入页3固定选中 Low 行；按 Enter 只在“编辑/非编辑”间切换。
 * 2) 【关键修复】当从“编辑态(1)→非编辑态(0)”时，立刻提交到 EEPROM（Limits_Set_*），
 *    避免被页3的差异刷新用旧值“打回”；提交成功后云端可按你的链路上报。
 * 3) SoilTemp(2) 不进入编辑页；可编辑项：Light(0)/SoilHumi(1)/CO2(3)/AirTemp(4 x10)/AirHumi(5)。
 * 4) 页切换防抖：切页后等待“松键”，确保“进入新页的第一个键”能正确生效。
 * 5) 页2差异刷新仅重画“数值区域”；设备开关只下发 485，不本地改 ON/OFF，等从机回报自行刷新。
 * 6) 页3也做差异刷新：当云端更新阈值（EEPROM 值变化）且当前不在编辑中时，仅重画 Low/High 行。
 * 7) CO2 文本去单位，避免超宽（页2与页3均如此）。
 */

#include "menu.h"      /* 头文件按你给定版本，不改动 */

/* =================== 阈值范围宏（如外部已定义，这里不会覆盖） =================== */
#ifndef LIMIT_LIGHT_MIN
#define LIMIT_LIGHT_MIN          0
#endif
#ifndef LIMIT_LIGHT_MAX
#define LIMIT_LIGHT_MAX          2000
#endif

#ifndef LIMIT_SOILHUMI_MIN
#define LIMIT_SOILHUMI_MIN       0
#endif
#ifndef LIMIT_SOILHUMI_MAX
#define LIMIT_SOILHUMI_MAX       100
#endif

#ifndef LIMIT_CO2_MIN
#define LIMIT_CO2_MIN            0
#endif
#ifndef LIMIT_CO2_MAX
#define LIMIT_CO2_MAX            5000
#endif

#ifndef LIMIT_AIRTEMP_MIN_C
#define LIMIT_AIRTEMP_MIN_C      0
#endif
#ifndef LIMIT_AIRTEMP_MAX_C
#define LIMIT_AIRTEMP_MAX_C      100
#endif
#ifndef LIMIT_AIRTEMP_MIN_X10
#define LIMIT_AIRTEMP_MIN_X10    (LIMIT_AIRTEMP_MIN_C * 10)   /* 0.1℃为1 */
#endif
#ifndef LIMIT_AIRTEMP_MAX_X10
#define LIMIT_AIRTEMP_MAX_X10    (LIMIT_AIRTEMP_MAX_C * 10)
#endif

#ifndef LIMIT_AIRHUMI_MIN
#define LIMIT_AIRHUMI_MIN        0
#endif
#ifndef LIMIT_AIRHUMI_MAX
#define LIMIT_AIRHUMI_MAX        100
#endif

/* =================== 外部数据与接口（来自你的工程） =================== */
extern u16 ReadDateVal_slave1[64];                         /* 从机1数据（仅用前9项） */
extern u16 ReadDateVal_slave2[64];                         /* 从机2数据（仅用前9项） */
extern u8  auto_slave;                                     /* 0=手动，1=自动 */


/* =================== 布局常量（16点阵，每行16px） =================== */
#define LINE_H          16
#define DATA_COUNT      9
#define DATA_LINES      4
#define FONT_SIZE       16
#define CHAR_W          8
#define VAL_X           80
#define BLANK_CH_COUNT  ((128 - VAL_X + CHAR_W - 1) / CHAR_W)

/* =================== 页面枚举/状态 =================== */
typedef enum { UI_PAGE_MENU = 0, UI_PAGE_DATA, UI_PAGE_LIMITS } ui_page_t;
static ui_page_t ui_page = UI_PAGE_MENU;            /* 当前页面：默认菜单页 */

static u8 menu_sel = 0;                             /* 菜单选中：0=Mode,1=slave1,2=slave2 */

static u8 data_slave = 1;                           /* 数据页当前从机：1 或 2 */
static u8 data_sel   = 0;                           /* 数据页选中索引：0..8 */
static u8 data_top   = 0;                           /* 数据页窗口顶部索引 */

static u16 cache1[DATA_COUNT];                      /* 从机1“最近显示值”缓存（页2差异刷新用） */
static u16 cache2[DATA_COUNT];                      /* 从机2“最近显示值”缓存（页2差异刷新用） */
static u8  cache_init_done = 0;                     /* 是否已同步过缓存 */

static volatile u8 ui_drawing = 0;                  /* 绘制锁：绘制时忽略按键 */
static u8 ui_wait_key_release = 0;                  /* 切页防抖：切页后等待“松键” */

/* =================== 页3编辑状态（只允许 0/1/3/4/5） =================== */
typedef struct {
    u8  metric_idx;   /* 指标索引：0 Light, 1 SoilHumi, 3 CO2, 4 AirTemp(x10), 5 AirHumi */
    u8  sel;          /* 行选择：0=Low，1=High */
    u8  editing;      /* 是否处于编辑态：1=正在改，0=未改 */
    u8  dirty;        /* 是否有未提交改动：1=有改动，0=无改动 */
    int v_lo;         /* Low 工作副本（AirTemp 用 x10） */
    int v_hi;         /* High 工作副本（AirTemp 用 x10） */
} edit_state_t;

static edit_state_t edit;       /* 全局编辑状态 */

/* =================== 小工具：清行 / 清数值区 / 夹逼 =================== */
static void OLED_ClearLineMode(u8 y, u8 mode)  /* 清整行（mode:1正常，0反显） */
{
    OLED_ShowString(0, y, (u8*)"                ", FONT_SIZE, mode); /* 16空格=128px */
}

static void OLED_ClearValueArea(u8 y, u8 mode) /* 只清 VAL_X 右侧的“数值区” */
{
    char blanks[BLANK_CH_COUNT + 1];
    int  i;
    for (i = 0; i < BLANK_CH_COUNT; i++) blanks[i] = ' ';
    blanks[BLANK_CH_COUNT] = '\0';
    OLED_ShowString(VAL_X, y, (u8*)blanks, FONT_SIZE, mode);
}

static int clamp_int(int v, int lo, int hi)     /* 把 v 限制到 [lo,hi] */
{
    if (v < lo) v = lo;
    else if (v > hi) v = hi;
    return v;
}

/* =================== 页面1：菜单页绘制 =================== */
void UI_DrawModeLine(u8 selected)                /* 只画第0行：Mode 行（Auto/Manual） */
{
    u8 mode = selected ? 0 : 1;                 /* 选中→反显 */
    const char *mode_str = auto_slave ? "Auto" : "Manual";

    OLED_ClearLineMode(0, mode);
    OLED_ShowString(0,  0, (u8*)"Mode:",  FONT_SIZE, mode);
    OLED_ShowString(56, 0, (u8*)mode_str, FONT_SIZE, mode);
}

static void UI_MenuDrawLine(u8 index, u8 selected)  /* 画菜单页第 index 行 */
{
    u8 y    = (u8)(index * LINE_H);
    u8 mode = selected ? 0 : 1;

    if (index == 0) { UI_DrawModeLine(selected); return; }

    OLED_ClearLineMode(y, mode);
    if (index == 1) OLED_ShowString(0, y, (u8*)"slave1_data", FONT_SIZE, mode);
    else            OLED_ShowString(0, y, (u8*)"slave2_data", FONT_SIZE, mode);
}

static void UI_MenuFullRedraw(void)               /* 菜单页整页重画 */
{
    OLED_Clear();
    UI_MenuDrawLine(0, (u8)(menu_sel==0));
    UI_MenuDrawLine(1, (u8)(menu_sel==1));
    UI_MenuDrawLine(2, (u8)(menu_sel==2));
}

static void UI_MenuUpdateSelection(u8 old_sel, u8 new_sel) /* 仅局部重画两行 */
{
    if (old_sel == new_sel) return;
    ui_drawing = 1;
    UI_MenuDrawLine(old_sel, 0);
    UI_MenuDrawLine(new_sel, 1);
    ui_drawing = 0;
}

void UI_MenuEnter(void)                           /* 外部入口：进入菜单页（页1） */
{
    ui_page  = UI_PAGE_MENU;
    menu_sel = 0;
    ui_wait_key_release = 1;                      /* 切页后先等“松键” */
    UI_MenuFullRedraw();
}

/* =================== 页面2：数据页绘制 =================== */
static const char* s_names[DATA_COUNT] = {        /* 9项标签文本 */
    "Light:", "SoilHumi:", "SoilTemp:", "CO2:", "AirTemp:", "AirHumi:", "Pump:", "Fan:", "LED:"
};

static void UI_DataSyncCache(u8 slave)            /* 首次/切换从机：同步缓存 */
{
    int  i;
    u16 *src = (slave==1) ? ReadDateVal_slave1 : ReadDateVal_slave2;
    u16 *dst = (slave==1) ? cache1            : cache2;
    for (i=0; i<DATA_COUNT; i++) dst[i] = src[i];
    cache_init_done = 1;
}

static void UI_FormatValue(u8 idx, u8 slave, char *out, size_t out_sz) /* 值→文本 */
{
    u16 *R = (slave==1) ? ReadDateVal_slave1 : ReadDateVal_slave2;

    switch (idx) {
        case 0:  (void)snprintf(out,out_sz,"%u",        (unsigned)R[0]);       break; /* Light */
        case 1:  (void)snprintf(out,out_sz,"%u%%",      (unsigned)R[1]);       break; /* SoilHumi */
        case 2:  (void)snprintf(out,out_sz,"%.1fC",      R[2]/10.0f);          break; /* SoilTemp(x10→℃) */
        case 3:  (void)snprintf(out,out_sz,"%u",        (unsigned)R[3]);       break; /* CO2（去单位） */
        case 4:  (void)snprintf(out,out_sz,"%.1fC",      R[4]/10.0f);          break; /* AirTemp */
        case 5:  (void)snprintf(out,out_sz,"%u%%",      (unsigned)R[5]);       break; /* AirHumi */
        case 6:  (void)snprintf(out,out_sz,"%s",         R[6] ? "ON":"OFF");   break; /* Pump */
        case 7:  (void)snprintf(out,out_sz,"%s",         R[7] ? "ON":"OFF");   break; /* Fan */
        case 8:  (void)snprintf(out,out_sz,"%s",         R[8] ? "ON":"OFF");   break; /* LED */
        default: (void)snprintf(out,out_sz,"-");                                    break;
    }
}

static void UI_DrawDataLabel(u8 row, u8 idx, u8 selected) /* 画左侧标签（整行底色） */
{
    u8 y    = (u8)(row * LINE_H);
    u8 mode = selected ? 0 : 1;

    OLED_ClearLineMode(y, mode);
    if (idx < DATA_COUNT)
        OLED_ShowString(0, y, (u8*)s_names[idx], FONT_SIZE, mode);
}

static void UI_DrawDataValue(u8 row, u8 idx, u8 selected) /* 只画右侧值区 */
{
    char val[24];
    u8   y    = (u8)(row * LINE_H);
    u8   mode = selected ? 0 : 1;

    if (idx >= DATA_COUNT) { OLED_ClearValueArea(y, mode); return; }
    UI_FormatValue(idx, data_slave, val, sizeof(val));
    OLED_ClearValueArea(y, mode);
    OLED_ShowString(VAL_X, y, (u8*)val, FONT_SIZE, mode);
}

static void UI_DataFullRedraw(void)               /* 数据页整页重画（四行窗口） */
{
    int i;
    OLED_Clear();
    for (i=0; i<DATA_LINES; i++) {
        u8 idx = (u8)(data_top + i);
        u8 sel = (u8)(idx == data_sel);
        UI_DrawDataLabel((u8)i, idx, sel);
        UI_DrawDataValue((u8)i, idx, sel);
    }
}

static void UI_DataUpdateSelection(u8 old_sel, u8 new_sel) /* 选中项变更：局部或滚动 */
{
    if (new_sel >= data_top && new_sel < (u8)(data_top + DATA_LINES) &&
        old_sel >= data_top && old_sel < (u8)(data_top + DATA_LINES))
    {
        u8 old_row;
        u8 new_row;

        ui_drawing = 1;
        old_row = (u8)(old_sel - data_top);
        new_row = (u8)(new_sel - data_top);
        UI_DrawDataLabel(old_row, old_sel, 0);
        UI_DrawDataValue(old_row, old_sel, 0);
        UI_DrawDataLabel(new_row, new_sel, 1);
        UI_DrawDataValue(new_row, new_sel, 1);
        ui_drawing = 0;
        return;
    }

    if (new_sel >= (u8)(data_top + DATA_LINES))
        data_top = (u8)(new_sel - (DATA_LINES - 1));
    else if (new_sel < data_top)
        data_top = new_sel;

    UI_DataFullRedraw();
}

static void UI_DataRefreshVisible(void)            /* 周期：只刷“变了”的可见行值区 */
{
    int  i;
    u16 *cur = (data_slave==1) ? ReadDateVal_slave1 : ReadDateVal_slave2;
    u16 *bak = (data_slave==1) ? cache1            : cache2;

    if (!cache_init_done) {
        UI_DataSyncCache(data_slave);
        UI_DataFullRedraw();
        return;
    }

    ui_drawing = 1;
    for (i=0; i<DATA_LINES; i++) {
        u8 idx = (u8)(data_top + i);
        if (idx >= DATA_COUNT) break;
        if (bak[idx] != cur[idx]) {
            bak[idx] = cur[idx];
            UI_DrawDataValue((u8)i, idx, (u8)(idx==data_sel));
        }
    }
    ui_drawing = 0;
}

/* 发送设备开关命令：只投递，不本地改显示，等从机回报后页2差异刷新自然更新 */
static void UI_SendDeviceToggleCmd(u8 idx)
{
    u16 *R     = (data_slave==1) ? ReadDateVal_slave1 : ReadDateVal_slave2;
    u8   slave = data_slave;
    u8   cur   = (u8)(R[idx] ? 1 : 0);
    u8   target= (u8)!cur;

    if      (idx == 6) RS485_PostBumpCmd(slave, target);
    else if (idx == 7) RS485_PostFanCmd (slave, target);
    else if (idx == 8) RS485_PostLedCmd (slave, target);
}

/* =================== 页面3：阈值编辑（只允许 0/1/3/4/5） =================== */
static const char* s_metric_name(u8 idx)   /* 标题英文名 */
{
    switch (idx) {
        case 0: return "Light";
        case 1: return "SoilHumi";
        case 3: return "CO2";
        case 4: return "AirTemp";
        case 5: return "AirHumi";
        default:return "";
    }
}

static void UI_EditLoad(u8 metric_idx)     /* 进入页3：从 EEPROM 载入工作副本 */
{
    edit.metric_idx = metric_idx;          /* 记录编辑项 */
    edit.sel        = 0;                   /* 固定从 Low 行开始 */
    edit.editing    = 0;                   /* 初始未编辑 */
    edit.dirty      = 0;                   /* 初始“无改动” */

    if      (metric_idx == 0) { edit.v_lo = (int)EE_ReadU16(EE_ADDR_LIGHT_L);     edit.v_hi = (int)EE_ReadU16(EE_ADDR_LIGHT_H); }
    else if (metric_idx == 1) { edit.v_lo = (int)EE_ReadU16(EE_ADDR_SOILHUMI_L);  edit.v_hi = (int)EE_ReadU16(EE_ADDR_SOILHUMI_H); }
    else if (metric_idx == 3) { edit.v_lo = (int)EE_ReadU16(EE_ADDR_CO2_L);       edit.v_hi = (int)EE_ReadU16(EE_ADDR_CO2_H); }
    else if (metric_idx == 4) { edit.v_lo = (int)EE_ReadU16(EE_ADDR_AIRTEMP_L_T); edit.v_hi = (int)EE_ReadU16(EE_ADDR_AIRTEMP_H_T); }
    else if (metric_idx == 5) { edit.v_lo = (int)EE_ReadU16(EE_ADDR_AIRHUMI_L);   edit.v_hi = (int)EE_ReadU16(EE_ADDR_AIRHUMI_H); }
    else                      { edit.v_lo = 0; edit.v_hi = 0; }

    /* 初次进入即做范围保护，避免历史异常值 */
    if      (metric_idx == 0) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_LIGHT_MIN,       LIMIT_LIGHT_MAX);
                                edit.v_hi = clamp_int(edit.v_hi, LIMIT_LIGHT_MIN,       LIMIT_LIGHT_MAX); }
    else if (metric_idx == 1) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_SOILHUMI_MIN,    LIMIT_SOILHUMI_MAX);
                                edit.v_hi = clamp_int(edit.v_hi, LIMIT_SOILHUMI_MIN,    LIMIT_SOILHUMI_MAX); }
    else if (metric_idx == 3) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_CO2_MIN,         LIMIT_CO2_MAX);
                                edit.v_hi = clamp_int(edit.v_hi, LIMIT_CO2_MIN,         LIMIT_CO2_MAX); }
    else if (metric_idx == 4) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_AIRTEMP_MIN_X10, LIMIT_AIRTEMP_MAX_X10);
                                edit.v_hi = clamp_int(edit.v_hi, LIMIT_AIRTEMP_MIN_X10, LIMIT_AIRTEMP_MAX_X10); }
    else if (metric_idx == 5) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_AIRHUMI_MIN,     LIMIT_AIRHUMI_MAX);
                                edit.v_hi = clamp_int(edit.v_hi, LIMIT_AIRHUMI_MIN,     LIMIT_AIRHUMI_MAX); }
}

static void UI_EditCommit(void)            /* 保存：范围保护 + Low≤High + 写回 */
{
    if      (edit.metric_idx == 0) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_LIGHT_MIN,       LIMIT_LIGHT_MAX);
                                     edit.v_hi = clamp_int(edit.v_hi, LIMIT_LIGHT_MIN,       LIMIT_LIGHT_MAX); }
    else if (edit.metric_idx == 1) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_SOILHUMI_MIN,    LIMIT_SOILHUMI_MAX);
                                     edit.v_hi = clamp_int(edit.v_hi, LIMIT_SOILHUMI_MIN,    LIMIT_SOILHUMI_MAX); }
    else if (edit.metric_idx == 3) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_CO2_MIN,         LIMIT_CO2_MAX);
                                     edit.v_hi = clamp_int(edit.v_hi, LIMIT_CO2_MIN,         LIMIT_CO2_MAX); }
    else if (edit.metric_idx == 4) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_AIRTEMP_MIN_X10, LIMIT_AIRTEMP_MAX_X10);
                                     edit.v_hi = clamp_int(edit.v_hi, LIMIT_AIRTEMP_MIN_X10, LIMIT_AIRTEMP_MAX_X10); }
    else if (edit.metric_idx == 5) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_AIRHUMI_MIN,     LIMIT_AIRHUMI_MAX);
                                     edit.v_hi = clamp_int(edit.v_hi, LIMIT_AIRHUMI_MIN,     LIMIT_AIRHUMI_MAX); }

    if (edit.v_lo > edit.v_hi) edit.v_lo = edit.v_hi;  /* 保证 Low ≤ High */

    /* 写回（你的 Limits_Set_* 已负责 EEPROM 与本地缓存；云端上报走你已有链路） */
    if      (edit.metric_idx == 0) { Limits_Set_LightLow((u16)edit.v_lo);      Limits_Set_LightHigh((u16)edit.v_hi); }
    else if (edit.metric_idx == 1) { Limits_Set_SoilHumiLow((u16)edit.v_lo);   Limits_Set_SoilHumiHigh((u16)edit.v_hi); }
    else if (edit.metric_idx == 3) { Limits_Set_CO2Low((u16)edit.v_lo);        Limits_Set_CO2High((u16)edit.v_hi); }
    else if (edit.metric_idx == 4) { Limits_Set_AirTempLow_x10((u16)edit.v_lo);Limits_Set_AirTempHigh_x10((u16)edit.v_hi); }
    else if (edit.metric_idx == 5) { Limits_Set_AirHumiLow((u16)edit.v_lo);    Limits_Set_AirHumiHigh((u16)edit.v_hi); }

    edit.dirty = 0;                               /* 已提交 → 清“脏”标记 */
}

static void UI_EditFormatValue(u8 metric_idx, int v, char *out, size_t out_sz) /* 数值→文本 */
{
    if      (metric_idx == 0) (void)snprintf(out, out_sz, "%d",    v);       /* Light 原值 */
    else if (metric_idx == 1) (void)snprintf(out, out_sz, "%d%%",  v);       /* SoilHumi 百分比 */
    else if (metric_idx == 3) (void)snprintf(out, out_sz, "%d",    v);       /* CO2（去单位） */
    else if (metric_idx == 4) (void)snprintf(out, out_sz, "%.1fC", v/10.0f); /* AirTemp 0.1℃ */
    else if (metric_idx == 5) (void)snprintf(out, out_sz, "%d%%",  v);       /* AirHumi 百分比 */
    else                      (void)snprintf(out, out_sz, "-");
}

static int UI_EditStep(u8 metric_idx)      /* 编辑步进 */
{
    if      (metric_idx == 3) return 10;   /* CO2：±10 */
    else if (metric_idx == 4) return 1;    /* AirTemp(x10)：±1=±0.1℃ */
    else                      return 1;    /* 其它：±1 */
}

static void UI_EditDrawTitle(void)         /* 行0：标题 “Set XXX” */
{
    u8  mode = 1;
    char title[20];
    OLED_ClearLineMode(0, mode);
    snprintf(title, sizeof(title), "Set %s", s_metric_name(edit.metric_idx));
    OLED_ShowString(0, 0, (u8*)title, FONT_SIZE, mode);
}

static void UI_EditDrawRow(u8 row, u8 is_low, u8 selected) /* 行1/2：Low/High */
{
    u8  y    = (u8)(row * LINE_H);
    u8  mode = selected ? 0 : 1;
    char lab[8];
    char val[24];

    OLED_ClearLineMode(y, mode);
    snprintf(lab, sizeof(lab), "%s:", is_low ? "Low" : "High");
    OLED_ShowString(0, y, (u8*)lab, FONT_SIZE, mode);

    UI_EditFormatValue(edit.metric_idx, is_low ? edit.v_lo : edit.v_hi, val, sizeof(val));
    OLED_ClearValueArea(y, mode);
    if (selected && edit.editing) {
        char buf[28];
        snprintf(buf, sizeof(buf), "%s*", val);
        OLED_ShowString(VAL_X, y, (u8*)buf, FONT_SIZE, mode);
    } else {
        OLED_ShowString(VAL_X, y, (u8*)val, FONT_SIZE, mode);
    }
}

static void UI_EditFullRedraw(void)        /* 页3整页重画（标题+Low+High） */
{
    OLED_Clear();
    UI_EditDrawTitle();
    UI_EditDrawRow(1, 1 /*Low*/,  (u8)(edit.sel==0));
    UI_EditDrawRow(2, 0 /*High*/, (u8)(edit.sel==1));
}

static void UI_EditUpdateSelection(u8 old_sel, u8 new_sel) /* Low/High 之间切换反显 */
{
    if (old_sel == new_sel) return;
    UI_EditDrawRow(1, 1, (u8)(new_sel==0));
    UI_EditDrawRow(2, 0, (u8)(new_sel==1));
}

static void UI_EditRedrawCurrentValue(void)/* 只重画“当前选中行”的数值（带/不带“*”） */
{
    if (edit.sel == 0) UI_EditDrawRow(1, 1, 1);
    else               UI_EditDrawRow(2, 0, 1);
}

static void UI_EditEnter(u8 metric_idx)    /* 从页2进入页3（只有 0/1/3/4/5 允许） */
{
    if (!(metric_idx==0 || metric_idx==1 || metric_idx==3 || metric_idx==4 || metric_idx==5))
        return;                             /* 非可编辑项（如 SoilTemp=2）直接忽略 */

    UI_EditLoad(metric_idx);                /* 载入工作副本 */
    ui_page = UI_PAGE_LIMITS;               /* 切到页3 */
    ui_wait_key_release = 1;                /* 切页后等待“松键”，避免首键丢失 */
    UI_EditFullRedraw();                    /* 整页绘制 */
}

/* =================== 按键处理（唯一入口） =================== */
void UI_HandleKeys(void)
{
    u8 key;

    if (ui_drawing) return;                 /* 绘制中 → 忽略按键 */

    key = KeyScan(0);                       /* 扫描键，0=无键 */

    /* 切页防抖：必须先看到一次“松键”，再开始接收按键 */
    if (ui_wait_key_release) {
        if (key == 0) ui_wait_key_release = 0;  /* 捕获到“松键” → 解除等待 */
        return;                                  /* 等待期间直接返回 */
    }

    if (key == 0) return;                   /* 无键 → 返回 */

    if (ui_page == UI_PAGE_MENU) {          /* ================= 页1：菜单 ================= */
        u8 old;

        if (key == PRES_up) {               /* 上：环形上移 */
            old = menu_sel;
            menu_sel = (u8)((menu_sel == 0) ? 2 : (menu_sel - 1));
            UI_MenuUpdateSelection(old, menu_sel);
        } else if (key == PRES_down) {      /* 下：环形下移 */
            old = menu_sel;
            menu_sel = (u8)((menu_sel + 1) % 3);
            UI_MenuUpdateSelection(old, menu_sel);
        } else if (key == PRES_enter) {     /* Enter：Mode 切换 / 进数据页 */
            if (menu_sel == 0) {            /* Mode 行 */
                auto_slave = (u8)!auto_slave;
                Limits_Set_AutoSlave((u8)auto_slave);
                UI_MenuDrawLine(0, (u8)(menu_sel==0));
            } else {                        /* 进入数据页（slave1/slave2） */
                data_slave = (u8)((menu_sel == 1) ? 1 : 2);
                data_sel   = 0;
                data_top   = 0;
                UI_DataSyncCache(data_slave);
                ui_page = UI_PAGE_DATA;
                ui_wait_key_release = 1;
                UI_DataFullRedraw();
            }
        }

    } else if (ui_page == UI_PAGE_DATA) {   /* ================= 页2：数据 ================= */
        if (key == PRES_back) {             /* Back：回菜单页 */
            ui_page  = UI_PAGE_MENU;
            menu_sel = 0;
            ui_wait_key_release = 1;
            UI_MenuFullRedraw();
            return;
        } else if (key == PRES_up) {        /* 上：普通上移 / 顶部跳到底部四行 */
            if (data_sel > 0) {
                u8 old = data_sel;
                data_sel--;
                UI_DataUpdateSelection(old, data_sel);
            } else {
                u8 old = data_sel;
                data_top = (DATA_COUNT > DATA_LINES) ? (u8)(DATA_COUNT - DATA_LINES) : 0;
                data_sel = (u8)(DATA_COUNT - 1);
                UI_DataUpdateSelection(old, data_sel);
            }
        } else if (key == PRES_down) {      /* 下：普通下移 / 底部跳回顶部四行 */
            if ((u16)(data_sel + 1) < DATA_COUNT) {
                u8 old = data_sel;
                data_sel++;
                UI_DataUpdateSelection(old, data_sel);
            } else {
                u8 old = data_sel;
                data_top = 0;
                data_sel = 0;
                UI_DataUpdateSelection(old, data_sel);
            }
        } else if (key == PRES_enter) {     /* Enter：设备开关 / 进编辑页 */
            if (data_sel == 6 || data_sel == 7 || data_sel == 8) {
                UI_SendDeviceToggleCmd(data_sel);   /* 只下发命令 */
            } else if (data_sel == 0 || data_sel == 1 || data_sel == 3 || data_sel == 4 || data_sel == 5) {
                UI_EditEnter(data_sel);             /* 进入页3编辑 */
            } else {
                /* SoilTemp(2) 不进编辑页 */
            }
        }

    } else {                                /* ================= 页3：阈值编辑 ================= */
        if (key == PRES_back) {             /* Back：保存并返回页2 */
            UI_EditCommit();                /* 保存到 EEPROM（及你的缓存/上报链路） */
            ui_page = UI_PAGE_DATA;         /* 切回页2 */
            ui_wait_key_release = 1;        /* 切页防抖 */
            UI_DataFullRedraw();            /* 重画页2 */
            return;
        } else if (key == PRES_enter) {     /* Enter：切换“编辑/非编辑” */
            u8 was_editing = edit.editing;  /* 记录切换前状态 */
            edit.editing = (u8)!edit.editing; /* 0?1 */

            if (was_editing && !edit.editing) {
                /* 从“编辑态→非编辑态”的这一刻：立即提交，
                   避免下一次 UI_Tick_1000ms 读旧 EEPROM 值把界面“打回”。 */
                UI_EditCommit();
            }
            UI_EditRedrawCurrentValue();    /* 只重画当前行（加/去“*”） */

        } else if (key == PRES_up) {        /* 上：切行 或 加值 */
            if (!edit.editing) {            /* 未编辑 → 在 Low/High 间切换 */
                u8 old = edit.sel;
                edit.sel = (u8)((edit.sel == 0) ? 1 : 0);
                UI_EditUpdateSelection(old, edit.sel);
            } else {                         /* 正在编辑 → 增加当前值（范围保护） */
                int step = UI_EditStep(edit.metric_idx);
                if (edit.sel == 0) edit.v_lo += step; else edit.v_hi += step;
                edit.dirty = 1;             /* 标记有改动 */

                if      (edit.metric_idx == 0) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_LIGHT_MIN,       LIMIT_LIGHT_MAX);
                                                 edit.v_hi = clamp_int(edit.v_hi, LIMIT_LIGHT_MIN,       LIMIT_LIGHT_MAX); }
                else if (edit.metric_idx == 1) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_SOILHUMI_MIN,    LIMIT_SOILHUMI_MAX);
                                                 edit.v_hi = clamp_int(edit.v_hi, LIMIT_SOILHUMI_MIN,    LIMIT_SOILHUMI_MAX); }
                else if (edit.metric_idx == 3) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_CO2_MIN,         LIMIT_CO2_MAX);
                                                 edit.v_hi = clamp_int(edit.v_hi, LIMIT_CO2_MIN,         LIMIT_CO2_MAX); }
                else if (edit.metric_idx == 4) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_AIRTEMP_MIN_X10, LIMIT_AIRTEMP_MAX_X10);
                                                 edit.v_hi = clamp_int(edit.v_hi, LIMIT_AIRTEMP_MIN_X10, LIMIT_AIRTEMP_MAX_X10); }
                else if (edit.metric_idx == 5) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_AIRHUMI_MIN,     LIMIT_AIRHUMI_MAX);
                                                 edit.v_hi = clamp_int(edit.v_hi, LIMIT_AIRHUMI_MIN,     LIMIT_AIRHUMI_MAX); }

                UI_EditRedrawCurrentValue(); /* 仅重画当前行数值（带“*”） */
            }
        } else if (key == PRES_down) {      /* 下：切行 或 减值 */
            if (!edit.editing) {            /* 未编辑 → 在 Low/High 间切换 */
                u8 old = edit.sel;
                edit.sel = (u8)((edit.sel == 0) ? 1 : 0);
                UI_EditUpdateSelection(old, edit.sel);
            } else {                         /* 正在编辑 → 减少当前值（范围保护） */
                int step = UI_EditStep(edit.metric_idx);
                if (edit.sel == 0) edit.v_lo -= step; else edit.v_hi -= step;
                edit.dirty = 1;             /* 标记有改动 */

                if      (edit.metric_idx == 0) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_LIGHT_MIN,       LIMIT_LIGHT_MAX);
                                                 edit.v_hi = clamp_int(edit.v_hi, LIMIT_LIGHT_MIN,       LIMIT_LIGHT_MAX); }
                else if (edit.metric_idx == 1) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_SOILHUMI_MIN,    LIMIT_SOILHUMI_MAX);
                                                 edit.v_hi = clamp_int(edit.v_hi, LIMIT_SOILHUMI_MIN,    LIMIT_SOILHUMI_MAX); }
                else if (edit.metric_idx == 3) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_CO2_MIN,         LIMIT_CO2_MAX);
                                                 edit.v_hi = clamp_int(edit.v_hi, LIMIT_CO2_MIN,         LIMIT_CO2_MAX); }
                else if (edit.metric_idx == 4) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_AIRTEMP_MIN_X10, LIMIT_AIRTEMP_MAX_X10);
                                                 edit.v_hi = clamp_int(edit.v_hi, LIMIT_AIRTEMP_MIN_X10, LIMIT_AIRTEMP_MAX_X10); }
                else if (edit.metric_idx == 5) { edit.v_lo = clamp_int(edit.v_lo, LIMIT_AIRHUMI_MIN,     LIMIT_AIRHUMI_MAX);
                                                 edit.v_hi = clamp_int(edit.v_hi, LIMIT_AIRHUMI_MIN,     LIMIT_AIRHUMI_MAX); }

                UI_EditRedrawCurrentValue(); /* 仅重画当前行数值（带“*”） */
            }
        }
    }
}

/* =================== 外部回调与周期任务 =================== */
void UI_OnAutoModeChanged(void)                        /* 若当前是菜单页，只重画第0行 */
{
    if (ui_page != UI_PAGE_MENU) return;
    UI_MenuDrawLine(0, (u8)(menu_sel == 0));
}

void UI_Tick_1000ms(void)                              /* 周期：差异刷新 */
{
    if (ui_page == UI_PAGE_DATA) {
        /* 页2：只在可见行的值发生变化时更新“数值区域” */
        UI_DataRefreshVisible();
    } else if (ui_page == UI_PAGE_LIMITS) {
        /* 页3：若非编辑中（且没有未提交的脏改动），则拉 EEPROM 做差异刷新，
           以响应“云端改阈值”的场景；避免覆盖正在编辑的临时值。 */
        if (!edit.editing && !edit.dirty) {
            int new_lo = edit.v_lo;
            int new_hi = edit.v_hi;
            u8  changed_lo = 0;
            u8  changed_hi = 0;

            if      (edit.metric_idx == 0) { new_lo = (int)EE_ReadU16(EE_ADDR_LIGHT_L);     new_hi = (int)EE_ReadU16(EE_ADDR_LIGHT_H);
                                            new_lo = clamp_int(new_lo, LIMIT_LIGHT_MIN,       LIMIT_LIGHT_MAX);
                                            new_hi = clamp_int(new_hi, LIMIT_LIGHT_MIN,       LIMIT_LIGHT_MAX); }
            else if (edit.metric_idx == 1) { new_lo = (int)EE_ReadU16(EE_ADDR_SOILHUMI_L);  new_hi = (int)EE_ReadU16(EE_ADDR_SOILHUMI_H);
                                            new_lo = clamp_int(new_lo, LIMIT_SOILHUMI_MIN,    LIMIT_SOILHUMI_MAX);
                                            new_hi = clamp_int(new_hi, LIMIT_SOILHUMI_MIN,    LIMIT_SOILHUMI_MAX); }
            else if (edit.metric_idx == 3) { new_lo = (int)EE_ReadU16(EE_ADDR_CO2_L);       new_hi = (int)EE_ReadU16(EE_ADDR_CO2_H);
                                            new_lo = clamp_int(new_lo, LIMIT_CO2_MIN,         LIMIT_CO2_MAX);
                                            new_hi = clamp_int(new_hi, LIMIT_CO2_MIN,         LIMIT_CO2_MAX); }
            else if (edit.metric_idx == 4) { new_lo = (int)EE_ReadU16(EE_ADDR_AIRTEMP_L_T); new_hi = (int)EE_ReadU16(EE_ADDR_AIRTEMP_H_T);
                                            new_lo = clamp_int(new_lo, LIMIT_AIRTEMP_MIN_X10, LIMIT_AIRTEMP_MAX_X10);
                                            new_hi = clamp_int(new_hi, LIMIT_AIRTEMP_MIN_X10, LIMIT_AIRTEMP_MAX_X10); }
            else if (edit.metric_idx == 5) { new_lo = (int)EE_ReadU16(EE_ADDR_AIRHUMI_L);   new_hi = (int)EE_ReadU16(EE_ADDR_AIRHUMI_H);
                                            new_lo = clamp_int(new_lo, LIMIT_AIRHUMI_MIN,     LIMIT_AIRHUMI_MAX);
                                            new_hi = clamp_int(new_hi, LIMIT_AIRHUMI_MIN,     LIMIT_AIRHUMI_MAX); }

            if (new_lo != edit.v_lo) { edit.v_lo = new_lo; changed_lo = 1; }
            if (new_hi != edit.v_hi) { edit.v_hi = new_hi; changed_hi = 1; }

            if (changed_lo) UI_EditDrawRow(1, 1, (u8)(edit.sel==0));  /* 重画 Low 行 */
            if (changed_hi) UI_EditDrawRow(2, 0, (u8)(edit.sel==1));  /* 重画 High 行 */
        }
    }
}

