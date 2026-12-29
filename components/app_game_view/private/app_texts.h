// SPDX-License-Identifier: Apache-2.0
/* Every text on screen as APP_TEXT(name, font, Korean, English, Chinese, Japanese), the
 * order of app_game_language_t. tools/art/bake_art.py reads this file and bakes the
 * characters it finds: run it after every change. A text with %lu or %s is a format; all
 * its translations take the same values in the same order. */
APP_TEXT(TITLE, ART_FONT_TITLE, "등대 오르기", "Lighthouse Climb", "灯塔攀登", "灯台のぼり")
APP_TEXT(TAGLINE, ART_FONT_BODY, "차오르는 바다, 꺼지면 안 되는 불빛", "The tide is rising. Keep the light alive.",
         "涨潮的海，不能熄灭的灯火", "満ちてくる海、消せない灯り")
APP_TEXT(FLOOR, ART_FONT_LABEL, "층", "floor", "层", "階")
APP_TEXT(SETTINGS, ART_FONT_LABEL, "설정", "Settings", "设置", "設定")
APP_TEXT(SETTINGS_HEAD, ART_FONT_HEAD, "설정", "Settings", "设置", "設定")
/* One per app_game_item_t, in its order. */
APP_TEXT(ITEM_DIFFICULTY, ART_FONT_ITEM, "난이도", "Difficulty", "难度", "難易度")
APP_TEXT(ITEM_VOLUME, ART_FONT_ITEM, "볼륨", "Volume", "音量", "音量")
APP_TEXT(ITEM_BRIGHTNESS, ART_FONT_ITEM, "밝기", "Brightness", "亮度", "明るさ")
APP_TEXT(ITEM_LANGUAGE, ART_FONT_ITEM, "언어", "Language", "语言", "言語")
APP_TEXT(ITEM_LEAVE, ART_FONT_ITEM, "메인 화면으로", "Main menu", "返回主页", "メイン画面へ")
APP_TEXT(ITEM_BACK, ART_FONT_ITEM, "돌아가기", "Back", "返回", "戻る")
/* The last row during a game, and a note beside "main menu". */
APP_TEXT(ITEM_RESUME, ART_FONT_ITEM, "게임 계속하기", "Resume game", "继续游戏", "ゲームを続ける")
APP_TEXT(RECORD_KEPT, ART_FONT_BODY, "기록은 저장돼요", "Your record is kept", "记录会保留", "記録は残ります")
/* The language itself, as its readers call it. */
APP_TEXT(LANGUAGE, ART_FONT_ITEM, "한국어", "English", "简体中文", "日本語")
/* One per app_game_difficulty_t, in its order. */
APP_TEXT(GENTLE, ART_FONT_LABEL, "잔잔", "Calm", "平静", "穏やか")
APP_TEXT(NORMAL, ART_FONT_LABEL, "보통", "Normal", "普通", "普通")
APP_TEXT(ROUGH, ART_FONT_LABEL, "거셈", "Rough", "汹涌", "荒波")
APP_TEXT(OFF, ART_FONT_LABEL, "끔", "Off", "关", "オフ")
APP_TEXT(CHARGING, ART_FONT_BODY, "충전 중", "Charging", "充电中", "充電中")
APP_TEXT(NEXT, ART_FONT_LABEL, "다음", "Next", "下一项", "次へ")
APP_TEXT(CHANGE, ART_FONT_LABEL, "바꾸기", "Change", "更改", "変更")
APP_TEXT(BACK, ART_FONT_LABEL, "돌아가기", "Back", "返回", "戻る")
APP_TEXT(MODES_HEAD, ART_FONT_HEAD, "모드 선택", "Choose a mode", "选择模式", "モード選択")
/* One per app_game_mode_t, in its order. */
APP_TEXT(MODE_CLASSIC, ART_FONT_ITEM, "기본", "Classic", "经典", "基本")
APP_TEXT(MODE_LANTERN, ART_FONT_ITEM, "등불 지키기", "Keep the Light", "守护灯火", "灯りを守れ")
APP_TEXT(MODE_CHALLENGE, ART_FONT_ITEM, "챌린지", "Challenge", "挑战", "チャレンジ")
/* One per app_game_mode_t, in its order. */
APP_TEXT(ABOUT_CLASSIC, ART_FONT_BODY, "한 번 헛디디면 끝", "One wrong step ends it", "踩空一次就结束", "一度踏み外したら終わり")
APP_TEXT(ABOUT_LANTERN, ART_FONT_BODY, "목숨 셋, 꺼져 가는 등불", "Three lives, a fading light",
         "三条命，渐暗的灯火", "ライフは三つ、消えゆく灯り")
APP_TEXT(ABOUT_CHALLENGE, ART_FONT_BODY, "고스트와 시간 겨루기", "Race your own ghost", "和幽灵比时间", "ゴーストとタイム勝負")
APP_TEXT(LANTERN_LABEL, ART_FONT_LABEL, "등불 지키기", "Keep the Light", "守护灯火", "灯りを守れ")
APP_TEXT(CHALLENGE_LABEL, ART_FONT_LABEL, "챌린지", "Challenge", "挑战", "チャレンジ")
APP_TEXT(TARGETS_HEAD, ART_FONT_HEAD, "목표를 고르세요", "Choose a goal", "选择目标", "目標を選ぼう")
/* Heights in a challenge, by size of the type. */
APP_TEXT(STEPS, ART_FONT_ITEM, "%lu층", "%lu steps", "%lu级", "%lu段")
APP_TEXT(STEPS_LABEL, ART_FONT_LABEL, "%lu층", "%lu steps", "%lu级", "%lu段")
APP_TEXT(STEPS_SCORE, ART_FONT_SCORE, "%lu층", "%lu steps", "%lu级", "%lu段")
APP_TEXT(PROGRESS, ART_FONT_LABEL, "%lu / %lu층", "%lu / %lu steps", "%lu / %lu级", "%lu / %lu段")
/* Steps and time of the best run. */
APP_TEXT(RECORD, ART_FONT_LABEL, "%lu층 %s", "%lu steps %s", "%lu级 %s", "%lu段 %s")
APP_TEXT(BEST_RECORD, ART_FONT_LABEL, "최고 %lu층 %s", "Best %lu steps %s", "最高 %lu级 %s", "最高 %lu段 %s")
APP_TEXT(NO_RECORD, ART_FONT_LABEL, "기록 없음", "No record", "没有记录", "記録なし")
APP_TEXT(GO, ART_FONT_LABEL, "출발", "Go", "出发", "出発")
/* Below the number of steps ahead of the ghost, or left to the goal. */
APP_TEXT(LEAD, ART_FONT_LABEL, "층", "steps", "级", "段")
APP_TEXT(LEFT_TO_GO, ART_FONT_LABEL, "남음", "left", "剩余", "残り")
APP_TEXT(STUMBLED, ART_FONT_LABEL, "헛디뎠어요!", "Stumbled!", "踩空了！", "踏み外した！")
APP_TEXT(GIVE_UP, ART_FONT_LABEL, "그만두기", "Give up", "放弃", "やめる")
APP_TEXT(ARRIVED, ART_FONT_HEAD, "도착!", "Arrived!", "到达！", "到着！")
APP_TEXT(SO_FAR, ART_FONT_HEAD, "여기까지", "This far", "到此为止", "ここまで")
APP_TEXT(FASTER, ART_FONT_LABEL, "고스트보다 %lu.%lu초 빨라요", "%lu.%lu s faster than the ghost",
         "比幽灵快 %lu.%lu秒", "ゴーストより %lu.%lu秒速い")
APP_TEXT(SLOWER, ART_FONT_LABEL, "고스트보다 %lu.%lu초 느려요", "%lu.%lu s slower than the ghost",
         "比幽灵慢 %lu.%lu秒", "ゴーストより %lu.%lu秒遅い")
APP_TEXT(TIED, ART_FONT_LABEL, "고스트와 같아요", "Tied with the ghost", "和幽灵打平", "ゴーストと同タイム")
APP_TEXT(FIRST_ARRIVAL, ART_FONT_LABEL, "첫 완주예요", "Your first finish!", "首次完成", "初めての完走")
APP_TEXT(START, ART_FONT_LABEL, "시작", "Start", "开始", "スタート")
APP_TEXT(STAGE, ART_FONT_LABEL, "단계", "stage", "阶段", "段階")
APP_TEXT(LIFE_LOST, ART_FONT_LABEL, "목숨 하나를 잃었어요", "You lost a life", "失去一条命", "ライフを一つ失った")
APP_TEXT(LIFE_UP, ART_FONT_LABEL, "목숨 하나를 되찾았어요", "You won back a life", "恢复一条命", "ライフが一つ戻った")
APP_TEXT(CLIMB, ART_FONT_LABEL, "오르기", "Climb", "攀登", "登る")
APP_TEXT(TURN, ART_FONT_LABEL, "전환", "Turn", "转向", "反転")
APP_TEXT(HOME, ART_FONT_LABEL, "처음", "Home", "首页", "ホーム")
APP_TEXT(AGAIN, ART_FONT_LABEL, "다시", "Again", "再来", "もう一度")
APP_TEXT(BIG_WAVE, ART_FONT_LABEL, "큰 파도!", "Big wave!", "大浪！", "大波！")
APP_TEXT(QUIT, ART_FONT_LABEL, "중단", "Quit", "中断", "中断")
APP_TEXT(RESUME, ART_FONT_LABEL, "계속하기", "Resume", "继续", "続ける")
APP_TEXT(PAUSED, ART_FONT_HEAD, "잠시 멈춤", "Paused", "暂停", "一時停止")
APP_TEXT(PAUSED_HINT, ART_FONT_LABEL, "화면을 누르면 이어집니다", "Touch the screen to go on", "触摸屏幕继续", "画面をタッチすると再開")
APP_TEXT(UNPLUGGED, ART_FONT_HEAD, "버튼 모듈이 빠졌어요", "Module unplugged", "按键模块已拔出", "ボタンが外れました")
APP_TEXT(UNPLUGGED_HINT, ART_FONT_LABEL, "화면을 누르면 터치로 이어집니다", "Touch the screen to play on",
         "触摸屏幕，用触控继续", "画面をタッチして続ける")
APP_TEXT(TOUCH_PLAY, ART_FONT_BODY, "버튼 모듈 없이 터치로 할 수 있어요", "No button module? Play by touch.",
         "没有按键模块也能触控游玩", "ボタンがなくてもタッチで遊べます")
APP_TEXT(TOUCH_HOW, ART_FONT_LABEL, "화면의 왼쪽과 오른쪽을 누르세요", "Touch the left or right side",
         "触摸屏幕左侧或右侧", "画面の左右をタッチ")
APP_TEXT(LIGHT_OUT, ART_FONT_HEAD, "불이 꺼졌어요", "The light went out", "灯火熄灭了", "灯りが消えた")
APP_TEXT(NEW_BEST, ART_FONT_HEAD, "새 기록!", "New record!", "新纪录！", "新記録！")
APP_TEXT(CAUGHT, ART_FONT_BODY, "파도에 잡혔습니다", "The waves caught you", "被海浪追上了", "波にのまれました")
APP_TEXT(FELL, ART_FONT_BODY, "발을 헛디뎠습니다", "You missed a step", "踩空了", "足を踏み外しました")
APP_TEXT(BURNT_OUT, ART_FONT_BODY, "등불이 다 타 버렸습니다", "The lantern burned out", "灯火燃尽了", "灯りが燃え尽きました")
APP_TEXT(BEST, ART_FONT_LABEL, "최고 %lu", "Best %lu", "最高 %lu", "最高 %lu")
APP_TEXT(BEST_SMALL, ART_FONT_BODY, "최고 %lu", "Best %lu", "最高 %lu", "最高 %lu")
APP_TEXT(BEST_AND_LEFT, ART_FONT_LABEL, "최고 %lu · %lu계단 남음", "Best %lu · %lu to go",
         "最高 %lu · 还差%lu级", "最高 %lu · あと%lu段")
