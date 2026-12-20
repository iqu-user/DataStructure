"""Generate the architecture diagram used by the project report."""

from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


ROOT = Path(__file__).resolve().parent
OUTPUT = ROOT / "images" / "system-architecture.png"

FONT_REGULAR = r"C:\Windows\Fonts\msyh.ttc"
FONT_BOLD = r"C:\Windows\Fonts\msyhbd.ttc"


def font(size: int, bold: bool = False):
    return ImageFont.truetype(FONT_BOLD if bold else FONT_REGULAR, size)


def center_text(draw, xy, text, text_font, fill, spacing=12):
    box = draw.multiline_textbbox((0, 0), text, font=text_font, spacing=spacing, align="center")
    width = box[2] - box[0]
    height = box[3] - box[1]
    draw.multiline_text(
        (xy[0] - width / 2, xy[1] - height / 2),
        text,
        font=text_font,
        fill=fill,
        spacing=spacing,
        align="center",
    )


def arrow(draw, x, start_y, end_y, fill):
    draw.line((x, start_y, x, end_y), fill=fill, width=5)
    draw.polygon([(x - 12, end_y - 16), (x + 12, end_y - 16), (x, end_y)], fill=fill)


def main():
    width, height = 1700, 1080
    image = Image.new("RGB", (width, height), "#F8FAFC")
    draw = ImageDraw.Draw(image)
    dark = "#1F2937"

    title_font = font(42, bold=True)
    section_font = font(29, bold=True)
    detail_font = font(24)
    small_font = font(21)

    draw.text((width // 2, 50), "高校选课管理系统 · 分层结构", font=title_font,
              fill=dark, anchor="mm")

    layers = [
        ("表示层", "main.c · ui.c", "控制台多级菜单、输入校验、保存提示", "#E8F1FB", "#2F5597"),
        ("业务层", "catalog.c · enrollment.c · query.c",
         "基础数据管理 ｜ 选课 / 退课 / 候补 / 自动转班 ｜ 查询与推荐", "#EEEAFB", "#6B46C1"),
        ("数据访问层", "fileio.c · csv.c",
         "CSV 解析与写出 ｜ 配置文件读取 ｜ 加载校验与缓存重算", "#EAF6EE", "#2F855A"),
        ("数据结构层", "哈希表 · 选课记录链表 · 开课记录链表 · FIFO 候补队列 · 7×12 课表",
         "手写核心数据结构，统一由 AppState 持有并管理生命周期", "#FFF4E5", "#B7791F"),
    ]

    x = 86
    layer_width = 1200
    layer_height = 150
    y = 126
    centers = []
    for heading, modules, detail, fill, outline in layers:
        draw.rounded_rectangle((x, y, x + layer_width, y + layer_height),
                               radius=18, fill=fill, outline=outline, width=3)
        draw.text((x + 28, y + 34), heading, font=section_font, fill=outline)
        draw.text((x + 238, y + 38), modules, font=detail_font, fill=dark)
        draw.text((x + 28, y + 94), detail, font=small_font, fill="#374151")
        centers.append((y, y + layer_height, outline))
        y += layer_height + 48

    for i in range(len(layers) - 1):
        arrow(draw, x + layer_width // 2, centers[i][1] + 2, centers[i + 1][0] - 3,
              centers[i][2])

    data_box = (1320, 470, 1648, 870)
    draw.rounded_rectangle(data_box, radius=18, fill="#F3F4F6", outline="#6B7280", width=3)
    draw.text((data_box[0] + 24, data_box[1] + 26), "数据文件", font=section_font,
              fill="#374151")
    file_lines = "data/\nconfig.txt\nstudents.csv\ncourses.csv\nofferings.csv\nselections.csv\nwaitlist.csv"
    draw.multiline_text((data_box[0] + 24, data_box[1] + 82), file_lines,
                        font=small_font, fill="#374151", spacing=13)
    arrow_y = 580
    draw.line((1228, arrow_y, data_box[0] - 4, arrow_y), fill="#6B7280", width=4)
    draw.polygon([(data_box[0] - 20, arrow_y - 11), (data_box[0] - 20, arrow_y + 11),
                  (data_box[0] - 3, arrow_y)], fill="#6B7280")

    draw.rounded_rectangle((86, 894, 1286, 1008), radius=18,
                           fill="#FFFFFF", outline="#94A3B8", width=2)
    draw.text((110, 911), "共享状态 AppState", font=section_font, fill="#334155")
    draw.text((110, 956),
              "students / courses / offerings / current_term / next_selection_no / next_waitlist_no",
              font=small_font, fill="#475569")

    draw.text((86, 1042), "C11  ·  链地址法哈希表  ·  链式 FIFO 候补队列  ·  CSV 持久化",
              font=small_font, fill="#64748B")

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    image.save(OUTPUT)
    print(OUTPUT)


if __name__ == "__main__":
    main()
