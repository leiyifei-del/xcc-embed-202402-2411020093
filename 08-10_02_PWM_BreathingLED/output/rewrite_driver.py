import json
import subprocess
import sys
import os

BASE = r"E:\stm32_project\08-10_02_PWM_BreathingLED"
SDK = r"D:\WorkBuddyData\resources\app.asar.unpacked\resources\plugins\workbuddy-builtin\skills\workbuddy-local-office-edit\edsdk.py"
FILE_ID = "E://stm32_project//08-10_02_PWM_BreathingLED//实验报告_PWM调光与按键控制呼吸灯_模板版.docx"
ARGS_FILE = os.path.join(BASE, "output", "_args.json")

# 原始模板中：标题节点 end_index，以及该节下需要删除的占位段落 start_index
SECTIONS = {
    1: {"heading_end": 133, "placeholders": [134, 161]},
    2: {"heading_end": 191, "placeholders": [192, 219, 247, 282]},
    3: {"heading_end": 311, "placeholders": [312, 339, 352, 360]},
    4: {"heading_end": 409, "placeholders": [410, 437, 455, 489, 514]},
    5: {"heading_end": 554, "placeholders": [555, 582, 600]},
    6: {"heading_end": 637, "placeholders": [638, 665, 688, 710, 736]},
}


def call(tool, payload):
    with open(ARGS_FILE, "w", encoding="utf-8") as f:
        json.dump(payload, f, ensure_ascii=False)
    cmd = ["python3", SDK, "call", tool, "--json-file", ARGS_FILE]
    result = subprocess.run(cmd, capture_output=True, text=True, encoding="utf-8")
    print(tool, "->", result.stdout.strip(), result.stderr.strip())
    if result.returncode != 0:
        raise SystemExit("SDK call failed: " + tool)


def rewrite(sec):
    info = SECTIONS[sec]
    # 从后往前删除占位段落，避免前面的索引漂移
    for idx in sorted(info["placeholders"], reverse=True):
        call("doc_delete_paragraph", {"file_id": FILE_ID, "idx": idx})
    html_path = os.path.join(BASE, "output", "sections", "sec%d.html" % sec)
    with open(html_path, encoding="utf-8") as f:
        html = f.read()
    call("doc_insert_html_content", {
        "file_id": FILE_ID,
        "idx": info["heading_end"] + 1,
        "html_text": html,
    })


if __name__ == "__main__":
    nums = [int(x) for x in sys.argv[1:]] or sorted(SECTIONS, reverse=True)
    for n in nums:
        print("=== section", n, "===")
        rewrite(n)
