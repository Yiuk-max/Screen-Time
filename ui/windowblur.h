#ifndef WINDOWBLUR_H
#define WINDOWBLUR_H

class QWidget;

// 原生标题栏外观辅助：深色标题栏 + 圆角窗口
//
// 这里只负责让系统标题栏与主题深浅一致。
namespace WindowBlur
{
void applyFrame(QWidget *window, bool dark);
}

#endif
