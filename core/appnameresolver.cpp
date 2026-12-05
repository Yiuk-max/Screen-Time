#include "appnameresolver.h"

#include <QFileInfo>
#include <QHash>

namespace {

QString processBaseName(const QString &processName, const QString &appPath)
{
    if (!appPath.isEmpty()) {
        const QFileInfo info(appPath);
        if (!info.fileName().isEmpty()) {
            return info.fileName();
        }
    }
    return processName;
}

QString normalizedKey(const QString &processName, const QString &appPath)
{
    return processBaseName(processName, appPath).toLower();
}

QString lookupKnownName(const QString &key)
{
    static const QHash<QString, QString> known = {
        {QStringLiteral("msedge"), QStringLiteral("微软 Edge 浏览器")},
        {QStringLiteral("msedge.exe"), QStringLiteral("微软 Edge 浏览器")},
        {QStringLiteral("chrome"), QStringLiteral("Google Chrome 浏览器")},
        {QStringLiteral("chrome.exe"), QStringLiteral("Google Chrome 浏览器")},
        {QStringLiteral("firefox"), QStringLiteral("Firefox 浏览器")},
        {QStringLiteral("firefox.exe"), QStringLiteral("Firefox 浏览器")},
        {QStringLiteral("brave"), QStringLiteral("Brave 浏览器")},
        {QStringLiteral("brave.exe"), QStringLiteral("Brave 浏览器")},
        {QStringLiteral("lockapp"), QStringLiteral("Windows 锁屏")},
        {QStringLiteral("lockapp.exe"), QStringLiteral("Windows 锁屏")},
        {QStringLiteral("htgame"), QStringLiteral("异环（游戏）")},
        {QStringLiteral("htgame.exe"), QStringLiteral("异环（游戏）")},
        {QStringLiteral("screentime"), QStringLiteral("Screen Time（本程序）")},
        {QStringLiteral("screentime.exe"), QStringLiteral("Screen Time（本程序）")},
        {QStringLiteral("explorer"), QStringLiteral("文件资源管理器")},
        {QStringLiteral("explorer.exe"), QStringLiteral("文件资源管理器")},
        {QStringLiteral("searchhost"), QStringLiteral("Windows 搜索")},
        {QStringLiteral("searchhost.exe"), QStringLiteral("Windows 搜索")},
        {QStringLiteral("wechat"), QStringLiteral("微信")},
        {QStringLiteral("wechat.exe"), QStringLiteral("微信")},
        {QStringLiteral("weixin"), QStringLiteral("微信")},
        {QStringLiteral("weixin.exe"), QStringLiteral("微信")},
        {QStringLiteral("qq"), QStringLiteral("QQ")},
        {QStringLiteral("qq.exe"), QStringLiteral("QQ")},
        {QStringLiteral("discord"), QStringLiteral("Discord")},
        {QStringLiteral("discord.exe"), QStringLiteral("Discord")},
        {QStringLiteral("code"), QStringLiteral("Visual Studio Code")},
        {QStringLiteral("code.exe"), QStringLiteral("Visual Studio Code")},
        {QStringLiteral("cursor"), QStringLiteral("Cursor 编辑器")},
        {QStringLiteral("cursor.exe"), QStringLiteral("Cursor 编辑器")},
        {QStringLiteral("devenv"), QStringLiteral("Visual Studio")},
        {QStringLiteral("devenv.exe"), QStringLiteral("Visual Studio")},
        {QStringLiteral("idea64"), QStringLiteral("IntelliJ IDEA")},
        {QStringLiteral("idea64.exe"), QStringLiteral("IntelliJ IDEA")},
        {QStringLiteral("pycharm64"), QStringLiteral("PyCharm")},
        {QStringLiteral("pycharm64.exe"), QStringLiteral("PyCharm")},
        {QStringLiteral("winword"), QStringLiteral("Microsoft Word")},
        {QStringLiteral("winword.exe"), QStringLiteral("Microsoft Word")},
        {QStringLiteral("excel"), QStringLiteral("Microsoft Excel")},
        {QStringLiteral("excel.exe"), QStringLiteral("Microsoft Excel")},
        {QStringLiteral("powerpnt"), QStringLiteral("Microsoft PowerPoint")},
        {QStringLiteral("powerpnt.exe"), QStringLiteral("Microsoft PowerPoint")},
        {QStringLiteral("steam"), QStringLiteral("Steam")},
        {QStringLiteral("steam.exe"), QStringLiteral("Steam")},
        {QStringLiteral("spotify"), QStringLiteral("Spotify")},
        {QStringLiteral("spotify.exe"), QStringLiteral("Spotify")},
        {QStringLiteral("notepad"), QStringLiteral("记事本")},
        {QStringLiteral("notepad.exe"), QStringLiteral("记事本")},
        {QStringLiteral("dwm"), QStringLiteral("桌面窗口管理器")},
        {QStringLiteral("dwm.exe"), QStringLiteral("桌面窗口管理器")},
        {QStringLiteral("taskmgr"), QStringLiteral("任务管理器")},
        {QStringLiteral("taskmgr.exe"), QStringLiteral("任务管理器")},
        {QStringLiteral("bilibili"), QStringLiteral("哔哩哔哩")},
        {QStringLiteral("bilibili.exe"), QStringLiteral("哔哩哔哩")},
        {QStringLiteral("cloudmusic"), QStringLiteral("网易云音乐")},
        {QStringLiteral("cloudmusic.exe"), QStringLiteral("网易云音乐")},
        {QStringLiteral("qqmusic"), QStringLiteral("QQ 音乐")},
        {QStringLiteral("qqmusic.exe"), QStringLiteral("QQ 音乐")},
        {QStringLiteral("douyin"), QStringLiteral("抖音")},
        {QStringLiteral("douyin.exe"), QStringLiteral("抖音")},
        {QStringLiteral("feishu"), QStringLiteral("飞书")},
        {QStringLiteral("feishu.exe"), QStringLiteral("飞书")},
        {QStringLiteral("dingtalk"), QStringLiteral("钉钉")},
        {QStringLiteral("dingtalk.exe"), QStringLiteral("钉钉")},
        {QStringLiteral("teams"), QStringLiteral("Microsoft Teams")},
        {QStringLiteral("teams.exe"), QStringLiteral("Microsoft Teams")},
        {QStringLiteral("slack"), QStringLiteral("Slack")},
        {QStringLiteral("slack.exe"), QStringLiteral("Slack")},
        {QStringLiteral("obs64"), QStringLiteral("OBS Studio")},
        {QStringLiteral("obs64.exe"), QStringLiteral("OBS Studio")},
        {QStringLiteral("vlc"), QStringLiteral("VLC 播放器")},
        {QStringLiteral("vlc.exe"), QStringLiteral("VLC 播放器")},

        // ==================== AI 助手 ====================
        {QStringLiteral("chatgpt"), QStringLiteral("ChatGPT")},
        {QStringLiteral("chatgpt.exe"), QStringLiteral("ChatGPT")},
        {QStringLiteral("claude"), QStringLiteral("Claude")},
        {QStringLiteral("claude.exe"), QStringLiteral("Claude")},
        {QStringLiteral("perplexity"), QStringLiteral("Perplexity")},
        {QStringLiteral("perplexity.exe"), QStringLiteral("Perplexity")},
        {QStringLiteral("copilot"), QStringLiteral("Microsoft Copilot")},
        {QStringLiteral("copilot.exe"), QStringLiteral("Microsoft Copilot")},

        // ==================== AI 编程工具 ====================
        {QStringLiteral("windsurf"), QStringLiteral("Windsurf 编辑器")},
        {QStringLiteral("windsurf.exe"), QStringLiteral("Windsurf 编辑器")},
        {QStringLiteral("antigravity"), QStringLiteral("Google Antigravity")},
        {QStringLiteral("antigravity.exe"), QStringLiteral("Google Antigravity")},
        {QStringLiteral("cursor-agent"), QStringLiteral("Cursor Agent")},
        {QStringLiteral("cursor-agent.exe"), QStringLiteral("Cursor Agent")},

        // ==================== AI 图片、视频、音频 ====================
        {QStringLiteral("firefly"), QStringLiteral("Adobe Firefly")},
        {QStringLiteral("firefly.exe"), QStringLiteral("Adobe Firefly")},
        {QStringLiteral("canva"), QStringLiteral("Canva")},
        {QStringLiteral("canva.exe"), QStringLiteral("Canva")},
        {QStringLiteral("runway"), QStringLiteral("Runway")},
        {QStringLiteral("runway.exe"), QStringLiteral("Runway")},
        {QStringLiteral("suno"), QStringLiteral("Suno AI")},
        {QStringLiteral("suno.exe"), QStringLiteral("Suno AI")},
        {QStringLiteral("elevenlabs"), QStringLiteral("ElevenLabs")},
        {QStringLiteral("elevenlabs.exe"), QStringLiteral("ElevenLabs")},

        // ==================== 办公软件 ====================
        {QStringLiteral("outlook"), QStringLiteral("Microsoft Outlook")},
        {QStringLiteral("outlook.exe"), QStringLiteral("Microsoft Outlook")},
        {QStringLiteral("msaccess"), QStringLiteral("Microsoft Access")},
        {QStringLiteral("msaccess.exe"), QStringLiteral("Microsoft Access")},
        {QStringLiteral("mspub"), QStringLiteral("Microsoft Publisher")},
        {QStringLiteral("mspub.exe"), QStringLiteral("Microsoft Publisher")},
        {QStringLiteral("onenote"), QStringLiteral("Microsoft OneNote")},
        {QStringLiteral("onenote.exe"), QStringLiteral("Microsoft OneNote")},
        {QStringLiteral("wps"), QStringLiteral("WPS Office")},
        {QStringLiteral("wps.exe"), QStringLiteral("WPS Office")},
        {QStringLiteral("wpp"), QStringLiteral("WPS 演示")},
        {QStringLiteral("wpp.exe"), QStringLiteral("WPS 演示")},
        {QStringLiteral("et"), QStringLiteral("WPS 表格")},
        {QStringLiteral("et.exe"), QStringLiteral("WPS 表格")},
        {QStringLiteral("soffice"), QStringLiteral("LibreOffice")},
        {QStringLiteral("soffice.exe"), QStringLiteral("LibreOffice")},
        {QStringLiteral("desktopeditors"), QStringLiteral("ONLYOFFICE")},
        {QStringLiteral("desktopeditors.exe"), QStringLiteral("ONLYOFFICE")},

        // ==================== 笔记与知识管理 ====================
        {QStringLiteral("notion"), QStringLiteral("Notion")},
        {QStringLiteral("notion.exe"), QStringLiteral("Notion")},
        {QStringLiteral("obsidian"), QStringLiteral("Obsidian")},
        {QStringLiteral("obsidian.exe"), QStringLiteral("Obsidian")},
        {QStringLiteral("evernote"), QStringLiteral("Evernote")},
        {QStringLiteral("evernote.exe"), QStringLiteral("Evernote")},
        {QStringLiteral("joplin"), QStringLiteral("Joplin")},
        {QStringLiteral("joplin.exe"), QStringLiteral("Joplin")},
        {QStringLiteral("yuque"), QStringLiteral("语雀")},
        {QStringLiteral("yuque.exe"), QStringLiteral("语雀")},
        {QStringLiteral("siyuan"), QStringLiteral("思源笔记")},
        {QStringLiteral("siyuan.exe"), QStringLiteral("思源笔记")},

        // ==================== PDF 与文件处理 ====================
        {QStringLiteral("acrobat"), QStringLiteral("Adobe Acrobat")},
        {QStringLiteral("acrobat.exe"), QStringLiteral("Adobe Acrobat")},
        {QStringLiteral("acrord32"), QStringLiteral("Adobe Acrobat Reader")},
        {QStringLiteral("acrord32.exe"), QStringLiteral("Adobe Acrobat Reader")},
        {QStringLiteral("foxitpdfreader"), QStringLiteral("Foxit PDF Reader")},
        {QStringLiteral("foxitpdfreader.exe"), QStringLiteral("Foxit PDF Reader")},
        {QStringLiteral("foxitphantom"), QStringLiteral("Foxit PDF Editor")},
        {QStringLiteral("foxitphantom.exe"), QStringLiteral("Foxit PDF Editor")},
        {QStringLiteral("sumatrapdf"), QStringLiteral("SumatraPDF")},
        {QStringLiteral("sumatrapdf.exe"), QStringLiteral("SumatraPDF")},
        {QStringLiteral("7zfm"), QStringLiteral("7-Zip")},
        {QStringLiteral("7zfm.exe"), QStringLiteral("7-Zip")},
        {QStringLiteral("everything"), QStringLiteral("Everything 文件搜索")},
        {QStringLiteral("everything.exe"), QStringLiteral("Everything 文件搜索")},
        {QStringLiteral("sharex"), QStringLiteral("ShareX")},
        {QStringLiteral("sharex.exe"), QStringLiteral("ShareX")},

        // ==================== 项目管理与流程工具 ====================
        {QStringLiteral("clickup"), QStringLiteral("ClickUp")},
        {QStringLiteral("clickup.exe"), QStringLiteral("ClickUp")},
        {QStringLiteral("winproj"), QStringLiteral("Microsoft Project")},
        {QStringLiteral("winproj.exe"), QStringLiteral("Microsoft Project")},
        {QStringLiteral("draw.io"), QStringLiteral("draw.io")},
        {QStringLiteral("draw.io.exe"), QStringLiteral("draw.io")},
        {QStringLiteral("deepl"), QStringLiteral("DeepL 翻译")},
        {QStringLiteral("deepl.exe"), QStringLiteral("DeepL 翻译")},

        // ==================== Steam 游戏：射击竞技 ====================
        {QStringLiteral("cs2"), QStringLiteral("Counter-Strike 2")},
        {QStringLiteral("cs2.exe"), QStringLiteral("Counter-Strike 2")},
        {QStringLiteral("TslGame"), QStringLiteral("PUBG")},
        {QStringLiteral("TslGame.exe"), QStringLiteral("PUBG")},
        {QStringLiteral("r5apex"), QStringLiteral("Apex Legends")},
        {QStringLiteral("r5apex.exe"), QStringLiteral("Apex Legends")},
        {QStringLiteral("RainbowSix"), QStringLiteral("彩虹六号：围攻")},
        {QStringLiteral("RainbowSix.exe"), QStringLiteral("彩虹六号：围攻")},
        {QStringLiteral("hl2"), QStringLiteral("Team Fortress 2")},
        {QStringLiteral("hl2.exe"), QStringLiteral("Team Fortress 2")},
        {QStringLiteral("Overwatch"), QStringLiteral("守望先锋 2")},
        {QStringLiteral("Overwatch.exe"), QStringLiteral("守望先锋 2")},
        {QStringLiteral("cod"), QStringLiteral("使命召唤")},
        {QStringLiteral("cod.exe"), QStringLiteral("使命召唤")},
        {QStringLiteral("bf6"), QStringLiteral("战地 6")},
        {QStringLiteral("bf6.exe"), QStringLiteral("战地 6")},
        {QStringLiteral("EscapeFromTarkov"), QStringLiteral("逃离塔科夫")},
        {QStringLiteral("EscapeFromTarkov.exe"), QStringLiteral("逃离塔科夫")},
        {QStringLiteral("RustClient"), QStringLiteral("Rust")},
        {QStringLiteral("RustClient.exe"), QStringLiteral("Rust")},
        {QStringLiteral("HuntGame"), QStringLiteral("猎杀：对决")},
        {QStringLiteral("HuntGame.exe"), QStringLiteral("猎杀：对决")},
        {QStringLiteral("ReadyOrNot"), QStringLiteral("严阵以待")},
        {QStringLiteral("ReadyOrNot.exe"), QStringLiteral("严阵以待")},
        {QStringLiteral("helldivers2"), QStringLiteral("绝地潜兵 2")},
        {QStringLiteral("helldivers2.exe"), QStringLiteral("绝地潜兵 2")},
        {QStringLiteral("Discovery"), QStringLiteral("The Finals")},
        {QStringLiteral("Discovery.exe"), QStringLiteral("The Finals")},
        {QStringLiteral("destiny2"), QStringLiteral("命运 2")},
        {QStringLiteral("destiny2.exe"), QStringLiteral("命运 2")},
        {QStringLiteral("Warframe"), QStringLiteral("星际战甲")},
        {QStringLiteral("Warframe.exe"), QStringLiteral("星际战甲")},
        {QStringLiteral("left4dead2"), QStringLiteral("求生之路 2")},
        {QStringLiteral("left4dead2.exe"), QStringLiteral("求生之路 2")},
        {QStringLiteral("FSD"), QStringLiteral("深岩银河")},
        {QStringLiteral("FSD.exe"), QStringLiteral("深岩银河")},

        // ==================== Steam 游戏：动作与冒险 ====================
        {QStringLiteral("eldenring"), QStringLiteral("艾尔登法环")},
        {QStringLiteral("eldenring.exe"), QStringLiteral("艾尔登法环")},
        {QStringLiteral("b1"), QStringLiteral("黑神话：悟空")},
        {QStringLiteral("b1.exe"), QStringLiteral("黑神话：悟空")},
        {QStringLiteral("Cyberpunk2077"), QStringLiteral("赛博朋克 2077")},
        {QStringLiteral("Cyberpunk2077.exe"), QStringLiteral("赛博朋克 2077")},
        {QStringLiteral("RDR2"), QStringLiteral("荒野大镖客 2")},
        {QStringLiteral("RDR2.exe"), QStringLiteral("荒野大镖客 2")},
        {QStringLiteral("GTA5"), QStringLiteral("GTA V")},
        {QStringLiteral("GTA5.exe"), QStringLiteral("GTA V")},
        {QStringLiteral("GTA6"), QStringLiteral("GTA IV")},
        {QStringLiteral("GTA6.exe"), QStringLiteral("GTA IV")},
        {QStringLiteral("witcher3"), QStringLiteral("巫师 3")},
        {QStringLiteral("witcher3.exe"), QStringLiteral("巫师 3")},
        {QStringLiteral("HogwartsLegacy"), QStringLiteral("霍格沃茨之遗")},
        {QStringLiteral("HogwartsLegacy.exe"), QStringLiteral("霍格沃茨之遗")},
        {QStringLiteral("GhostOfTsushima"), QStringLiteral("对马岛之魂")},
        {QStringLiteral("GhostOfTsushima.exe"), QStringLiteral("对马岛之魂")},
        {QStringLiteral("sekiro"), QStringLiteral("只狼")},
        {QStringLiteral("sekiro.exe"), QStringLiteral("只狼")},
        {QStringLiteral("DarkSoulsIII"), QStringLiteral("黑暗之魂 3")},
        {QStringLiteral("DarkSoulsIII.exe"), QStringLiteral("黑暗之魂 3")},
        {QStringLiteral("MonsterHunterWorld"), QStringLiteral("怪物猎人：世界")},
        {QStringLiteral("MonsterHunterWorld.exe"), QStringLiteral("怪物猎人：世界")},
        {QStringLiteral("MonsterHunterWilds"), QStringLiteral("怪物猎人：荒野")},
        {QStringLiteral("MonsterHunterWilds.exe"), QStringLiteral("怪物猎人：荒野")},
        {QStringLiteral("GoW"), QStringLiteral("战神")},
        {QStringLiteral("GoW.exe"), QStringLiteral("战神")},
        {QStringLiteral("GoWR"), QStringLiteral("战神：诸神黄昏")},
        {QStringLiteral("GoWR.exe"), QStringLiteral("战神：诸神黄昏")},
        {QStringLiteral("Spider-Man"), QStringLiteral("漫威蜘蛛侠")},
        {QStringLiteral("Spider-Man.exe"), QStringLiteral("漫威蜘蛛侠")},
        {QStringLiteral("HorizonZeroDawn"), QStringLiteral("地平线：零之曙光")},
        {QStringLiteral("HorizonZeroDawn.exe"), QStringLiteral("地平线：零之曙光")},
        {QStringLiteral("HorizonForbiddenWest"), QStringLiteral("地平线：西之绝境")},
        {QStringLiteral("HorizonForbiddenWest.exe"), QStringLiteral("地平线：西之绝境")},
        {QStringLiteral("ACValhalla"), QStringLiteral("刺客信条：英灵殿")},
        {QStringLiteral("ACValhalla.exe"), QStringLiteral("刺客信条：英灵殿")},
        {QStringLiteral("re4"), QStringLiteral("生化危机 4")},
        {QStringLiteral("re4.exe"), QStringLiteral("生化危机 4")},
        {QStringLiteral("SHProto"), QStringLiteral("寂静岭 2")},
        {QStringLiteral("SHProto.exe"), QStringLiteral("寂静岭 2")},

        // ==================== Steam 游戏：RPG 与生存沙盒 ====================
        {QStringLiteral("bg3"), QStringLiteral("博德之门 3")},
        {QStringLiteral("bg3.exe"), QStringLiteral("博德之门 3")},
        {QStringLiteral("PathOfExileSteam"), QStringLiteral("流放之路")},
        {QStringLiteral("PathOfExileSteam.exe"), QStringLiteral("流放之路")},
        {QStringLiteral("PathOfExile_x64Steam"), QStringLiteral("流放之路 2")},
        {QStringLiteral("PathOfExile_x64Steam.exe"), QStringLiteral("流放之路 2")},
        {QStringLiteral("Diablo IV"), QStringLiteral("暗黑破坏神 4")},
        {QStringLiteral("Diablo IV.exe"), QStringLiteral("暗黑破坏神 4")},
        {QStringLiteral("ffxiv_dx11"), QStringLiteral("最终幻想 14")},
        {QStringLiteral("ffxiv_dx11.exe"), QStringLiteral("最终幻想 14")},
        {QStringLiteral("LOSTARK"), QStringLiteral("失落的方舟")},
        {QStringLiteral("LOSTARK.exe"), QStringLiteral("失落的方舟")},
        {QStringLiteral("Palworld"), QStringLiteral("幻兽帕鲁")},
        {QStringLiteral("Palworld.exe"), QStringLiteral("幻兽帕鲁")},
        {QStringLiteral("valheim"), QStringLiteral("英灵神殿")},
        {QStringLiteral("valheim.exe"), QStringLiteral("英灵神殿")},
        {QStringLiteral("ArkAscended"), QStringLiteral("方舟：生存飞升")},
        {QStringLiteral("ArkAscended.exe"), QStringLiteral("方舟：生存飞升")},
        {QStringLiteral("Terraria"), QStringLiteral("泰拉瑞亚")},
        {QStringLiteral("Terraria.exe"), QStringLiteral("泰拉瑞亚")},
        {QStringLiteral("javaw"), QStringLiteral("Minecraft 我的世界")},
        {QStringLiteral("javaw.exe"), QStringLiteral("Minecraft 我的世界")},
        {QStringLiteral("DontStarveTogether"), QStringLiteral("饥荒联机版")},
        {QStringLiteral("DontStarveTogether.exe"), QStringLiteral("饥荒联机版")},
        {QStringLiteral("7DaysToDie"), QStringLiteral("七日杀")},
        {QStringLiteral("7DaysToDie.exe"), QStringLiteral("七日杀")},
        {QStringLiteral("ProjectZomboid64"), QStringLiteral("僵尸毁灭工程")},
        {QStringLiteral("ProjectZomboid64.exe"), QStringLiteral("僵尸毁灭工程")},
        {QStringLiteral("SonsOfTheForest"), QStringLiteral("森林之子")},
        {QStringLiteral("SonsOfTheForest.exe"), QStringLiteral("森林之子")},
        {QStringLiteral("TheForest"), QStringLiteral("森林")},
        {QStringLiteral("TheForest.exe"), QStringLiteral("森林")},
        {QStringLiteral("Subnautica"), QStringLiteral("深海迷航")},
        {QStringLiteral("Subnautica.exe"), QStringLiteral("深海迷航")},
        {QStringLiteral("NMS"), QStringLiteral("无人深空")},
        {QStringLiteral("NMS.exe"), QStringLiteral("无人深空")},
        {QStringLiteral("DayZ_x64"), QStringLiteral("DayZ")},
        {QStringLiteral("DayZ_x64.exe"), QStringLiteral("DayZ")},
        {QStringLiteral("SkyrimSE"), QStringLiteral("上古卷轴 5：天际")},
        {QStringLiteral("SkyrimSE.exe"), QStringLiteral("上古卷轴 5：天际")},

        // ==================== Steam 游戏：模拟经营与策略 ====================
        {QStringLiteral("Cities2"), QStringLiteral("城市：天际线 2")},
        {QStringLiteral("Cities2.exe"), QStringLiteral("城市：天际线 2")},
        {QStringLiteral("Cities"), QStringLiteral("城市：天际线")},
        {QStringLiteral("Cities.exe"), QStringLiteral("城市：天际线")},
        {QStringLiteral("RimWorldWin64"), QStringLiteral("环世界")},
        {QStringLiteral("RimWorldWin64.exe"), QStringLiteral("环世界")},
        {QStringLiteral("Factorio"), QStringLiteral("异星工厂")},
        {QStringLiteral("Factorio.exe"), QStringLiteral("异星工厂")},
        {QStringLiteral("FactoryGame"), QStringLiteral("幸福工厂")},
        {QStringLiteral("FactoryGame.exe"), QStringLiteral("幸福工厂")},
        {QStringLiteral("DSPGAME"), QStringLiteral("戴森球计划")},
        {QStringLiteral("DSPGAME.exe"), QStringLiteral("戴森球计划")},
        {QStringLiteral("OxygenNotIncluded"), QStringLiteral("缺氧")},
        {QStringLiteral("OxygenNotIncluded.exe"), QStringLiteral("缺氧")},
        {QStringLiteral("Stardew Valley"), QStringLiteral("星露谷物语")},
        {QStringLiteral("Stardew Valley.exe"), QStringLiteral("星露谷物语")},
        {QStringLiteral("eurotrucks2"), QStringLiteral("欧洲卡车模拟 2")},
        {QStringLiteral("eurotrucks2.exe"), QStringLiteral("欧洲卡车模拟 2")},
        {QStringLiteral("amtrucks"), QStringLiteral("美国卡车模拟")},
        {QStringLiteral("amtrucks.exe"), QStringLiteral("美国卡车模拟")},
        {QStringLiteral("FlightSimulator2024"), QStringLiteral("微软模拟飞行 2024")},
        {QStringLiteral("FlightSimulator2024.exe"), QStringLiteral("微软模拟飞行 2024")},
        {QStringLiteral("hoi4"), QStringLiteral("钢铁雄心 4")},
        {QStringLiteral("hoi4.exe"), QStringLiteral("钢铁雄心 4")},
        {QStringLiteral("eu4"), QStringLiteral("欧陆风云 4")},
        {QStringLiteral("eu4.exe"), QStringLiteral("欧陆风云 4")},
        {QStringLiteral("ck3"), QStringLiteral("十字军之王 3")},
        {QStringLiteral("ck3.exe"), QStringLiteral("十字军之王 3")},
        {QStringLiteral("Warhammer3"), QStringLiteral("全面战争：战锤 3")},
        {QStringLiteral("Warhammer3.exe"), QStringLiteral("全面战争：战锤 3")},
        {QStringLiteral("CivilizationVI"), QStringLiteral("文明 6")},
        {QStringLiteral("CivilizationVI.exe"), QStringLiteral("文明 6")},
        {QStringLiteral("CivilizationVII"), QStringLiteral("文明 7")},
        {QStringLiteral("CivilizationVII.exe"), QStringLiteral("文明 7")},
        {QStringLiteral("AoE2DE_s"), QStringLiteral("帝国时代 2：决定版")},
        {QStringLiteral("AoE2DE_s.exe"), QStringLiteral("帝国时代 2：决定版")},
        {QStringLiteral("Anno1800"), QStringLiteral("纪元 1800")},
        {QStringLiteral("Anno1800.exe"), QStringLiteral("纪元 1800")},
        {QStringLiteral("Football Manager"), QStringLiteral("足球经理")},

        // ==================== Steam 游戏：独立游戏与 Roguelike ====================
        {QStringLiteral("Hades"), QStringLiteral("哈迪斯")},
        {QStringLiteral("Hades.exe"), QStringLiteral("哈迪斯")},
        {QStringLiteral("Hades2"), QStringLiteral("哈迪斯 2")},
        {QStringLiteral("Hades2.exe"), QStringLiteral("哈迪斯 2")},
        {QStringLiteral("hollow_knight"), QStringLiteral("空洞骑士")},
        {QStringLiteral("hollow_knight.exe"), QStringLiteral("空洞骑士")},
        {QStringLiteral("Hollow Knight Silksong"), QStringLiteral("空洞骑士：丝之歌")},
        {QStringLiteral("Hollow Knight Silksong.exe"), QStringLiteral("空洞骑士：丝之歌")},
        {QStringLiteral("deadcells"), QStringLiteral("死亡细胞")},
        {QStringLiteral("deadcells.exe"), QStringLiteral("死亡细胞")},
        {QStringLiteral("SlayTheSpire"), QStringLiteral("杀戮尖塔")},
        {QStringLiteral("SlayTheSpire.exe"), QStringLiteral("杀戮尖塔")},
        {QStringLiteral("SlayTheSpire2"), QStringLiteral("杀戮尖塔 2")},
        {QStringLiteral("SlayTheSpire2.exe"), QStringLiteral("杀戮尖塔 2")},
        {QStringLiteral("Balatro"), QStringLiteral("小丑牌")},
        {QStringLiteral("Balatro.exe"), QStringLiteral("小丑牌")},
        {QStringLiteral("VampireSurvivors"), QStringLiteral("吸血鬼幸存者")},
        {QStringLiteral("VampireSurvivors.exe"), QStringLiteral("吸血鬼幸存者")},
        {QStringLiteral("UNDERTALE"), QStringLiteral("传说之下")},
        {QStringLiteral("UNDERTALE.exe"), QStringLiteral("传说之下")},
        {QStringLiteral("Cuphead"), QStringLiteral("茶杯头")},
        {QStringLiteral("Cuphead.exe"), QStringLiteral("茶杯头")},
        {QStringLiteral("Celeste"), QStringLiteral("蔚蓝")},
        {QStringLiteral("Celeste.exe"), QStringLiteral("蔚蓝")},
        {QStringLiteral("DAVE THE DIVER"), QStringLiteral("潜水员戴夫")},
        {QStringLiteral("DAVE THE DIVER.exe"), QStringLiteral("潜水员戴夫")},
        {QStringLiteral("Lethal Company"), QStringLiteral("致命公司")},
        {QStringLiteral("Lethal Company.exe"), QStringLiteral("致命公司")},
        {QStringLiteral("Phasmophobia"), QStringLiteral("恐鬼症")},
        {QStringLiteral("Phasmophobia.exe"), QStringLiteral("恐鬼症")},
        {QStringLiteral("Among Us"), QStringLiteral("Among Us")},
        {QStringLiteral("Among Us.exe"), QStringLiteral("Among Us")},
        {QStringLiteral("Content Warning"), QStringLiteral("Content Warning")},
        {QStringLiteral("Content Warning.exe"), QStringLiteral("Content Warning")},
        {QStringLiteral("Arc Raiders"), QStringLiteral("ARC Raiders")},
        {QStringLiteral("Arc Raiders.exe"), QStringLiteral("ARC Raiders")},
        {QStringLiteral("Deadlock"), QStringLiteral("Deadlock")},
        {QStringLiteral("Deadlock.exe"), QStringLiteral("Deadlock")}

    };

    if (known.contains(key)) {
        return known.value(key);
    }

    const QString withoutExe = key.endsWith(QStringLiteral(".exe"))
        ? key.chopped(4)
        : key;
    if (known.contains(withoutExe)) {
        return known.value(withoutExe);
    }
    return QString();
}

QString formatDurationShort(int seconds)
{
    const int hours = seconds / 3600;
    const int minutes = (seconds % 3600) / 60;
    if (hours > 0) {
        return QStringLiteral("%1小时%2分钟").arg(hours).arg(minutes);
    }
    if (minutes > 0) {
        return QStringLiteral("%1分钟").arg(minutes);
    }
    return QStringLiteral("不足1分钟");
}

} // namespace

QString resolveAppDisplayName(const QString &processName, const QString &appPath)
{
    const QString key = normalizedKey(processName, appPath);
    const QString known = lookupKnownName(key);
    if (!known.isEmpty()) {
        return known;
    }
    return QString();
}

QString formatProcessHintLine(const QString &processName,
                              const QString &appPath,
                              int durationSeconds)
{
    const QString base = processBaseName(processName, appPath);
    const QString known = resolveAppDisplayName(processName, appPath);
    QString line = QStringLiteral("- 进程: %1，时长: %2").arg(base, formatDurationShort(durationSeconds));
    if (!known.isEmpty()) {
        line += QStringLiteral("，本地识别: %1").arg(known);
    }
    if (!appPath.isEmpty()) {
        line += QStringLiteral("，路径: %1").arg(appPath);
    }
    return line;
}
