/*
 * addin-demo — 一个最小的 Casio fx-9860GII Add-in（g1a）示例，基于 gint 运行时。
 *
 * 功能：清屏显示标题 -> 主循环读取按键并回显按键码 -> 按 EXIT 退出。
 *
 * 编译（需先装好 fxSDK，见项目根目录 README.md / setup-wsl.sh）：
 *   fxsdk build-fx          -> 生成 addin-demo.g1a
 *
 * 用到的 gint API：
 *   dclear / dtext / dprint / dupdate   显示
 *   getkey / key_event_t / KEY_EXIT     键盘
 */

#include <gint/display.h>
#include <gint/keyboard.h>
#include <gint/keycodes.h>

int main(void)
{
	/* 清屏 + 标题 */
	dclear(C_WHITE);
	dtext(1, 1, C_BLACK, "Hello, fx-9860GII!");
	dtext(1, 9, C_BLACK, "Add-in demo (gint)");
	dtext(1, 17, C_BLACK, "Press any key...");
	dtext(1, 25, C_BLACK, "EXIT to quit");
	dupdate();

	/* 主循环：读按键 -> 回显按键码 -> EXIT 退出 */
	while (1) {
		key_event_t ev = getkey();

		if (ev.key == KEY_EXIT)
			break;

		dclear(C_WHITE);
		dtext(1, 1, C_BLACK, "Key pressed:");
		dprint(1, 9, C_BLACK, "code = %d (0x%02x)", ev.key, ev.key);
		dtext(1, 17, C_BLACK, "Press EXIT to quit");
		dupdate();
	}

	return 0;
}
