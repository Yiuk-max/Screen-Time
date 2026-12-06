删掉动画和展开菜单
AI报告页面删掉"基于屏幕使用数据生成分析报告"这个label

支持openAI 格式API接入，设置新增一栏选择模型
prompt 改为文件存储，允许用户修改

删掉黑色主题，和跟随系统，增加随机主题选项

增加圣诞主题颜色，左侧工具栏新增背景图(只上传纯色轮廓图，有氛围+兼容多主题配色+低难度改造)
AI报告页面改为每个报告一栏，显示时间，可以筛选查看周报日报，点击后打开报告内容页面，把整个AI报告页面覆盖
AI报告删掉程序和时间分类贴标签的代码，让AI发挥


已生成AI报告成屎山，直接存到setting了，改为存数据库，给 SQLite 新增一张表：
CREATE TABLE ai_reports (
    report_id TEXT PRIMARY KEY,
    start_date TEXT,
    end_date TEXT,
    report_type TEXT,
    content TEXT,
    created_at TEXT,
    serial_number INTEGER,
    is_auto_generated INTEGER
);


审查
core/✅


