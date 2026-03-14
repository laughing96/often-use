from PIL import Image, ImageDraw, ImageFont
from PIL.ImageDraw import ImageDraw
from pptx.dml.color import RGBColor
import os
from pptx.shapes.graphfrm import GraphicFrame
from pptx.shapes.autoshape import Shape
from pptx.table import Table
from pptx.enum.shapes import PROG_ID
from pptx.enum.text import MSO_ANCHOR, MSO_AUTO_SIZE, PP_ALIGN
from pptx.util import Cm, Pt



def get_placeholders(slide):
    """
    输出所有占位符
    """
    for shape in slide.placeholders:
        phf = shape.placeholder_format
        print(f"{phf.idx} - {shape.name}-{phf.type}")


def is_chinese(char):
    return "\u4e00" <= char <= "\u9fff"

def set_font_format(
        font_object,
        ch_name='宋体',
        en_name='Arial',
        size=18,
        r=0, g=0,b=0,
        is_bold=False,
        is_italic=False
        ):
    run_font = font_object
    font_object = run_font.font
    font_object.size = Pt(size)
    font_object.color.rgb = RGBColor(r,g,b)
    font_object.bold = is_bold
    font_object.italic = is_italic
    if any(is_chinese(c) for c in run_font.text):
        font_object.name = ch_name
    else:
        font_object.name = en_name
    return font_object

def write_data(shape, text):
    text_box = shape
    tf = shape.text_frame
    tf.clear()
    text_box.text = text
    note_font = tf.paragraphs[0].runs[0]
    set_font_format(font_object=note_font, en_name='Arial', ch_name='宋体', 
                    size= 24, r=242, g=242, b=242, is_bold=False)


def confirm_table_format(table:Table, row, col, en_name='Arial', size=14):
    for table_font in table.cell(row, col).text_frame.paragraphs[0].runs:
        table_font = table.cell(row, col).text_frame.paragraphs[0].runs[0]
        set_font_format(font_object=table_font, size=size, en_name=en_name,)
    for paragraph in table.cell(row, col).text_frame.paragraphs:
        paragraph.alignment = PP_ALIGN.CENTER
    table.cell(row, col).vertical_anchor = MSO_ANCHOR.MIDDLE # 垂直居中
    # table.cell(row, col).auto_size = MSO_AUTO_SIZE.SHAPE_TO_FIT_TEXT


def write_table(shape:GraphicFrame, data):
    if data == []:
        return 
    table = shape.table
    rows_start = 0
    row_end = 8
    col_start =1
    col_end = 1
    for row in range(rows_start, row_end):
        for col in range(col_start, col_end):
            table.cell(row, col).text = str(data[row])
            confirm_table_format(table, row, col)


def insert_file_ole(slide, insert_file,icon_path,
                    width:float=2.6,
                    height:float=2.6,
                    left:float =19,
                    top: float=15):
    if os.path.exists(insert_file):
        ob_file = combine_excel_icon_with_text(icon_path, os.path.basename(insert_file))
        slide.shapes.add_ole_object(
                ob_file,
                PROG_ID.XLSX,
                width=Cm(width),
                height=Cm(height),
                left=Cm(left),
                top=Cm(top)
                )

def combine_excel_icon_with_text(icon_path, text, output_path="excel_with_text.png", size=(250, 300)):
    """
    text 自定义文字
    """
    img = Image.new("RGB", size, color="white")
    draw = ImageDraw.Draw(img)

    try:
        icon = Image.open(icon_path).convert("RGB")
        icon.thumbnail((150, 150), Image.Resampling.LANCZOS) # 缩放
    except FileNotFoundError:
        print(f"未找到图标{icon_path}")
        return 
    icon_left = (size[0] - icon.width) // 2
    icon_top = 20
    img.paste(icon, (icon_left, icon_top))

    try:
        font = ImageFont.truetype("simhei.ttf", 30)
    except BaseException:
        try:
            font = ImageFont.truetype("Arial Unicode.ttf",20)
        except BaseException:
            font = ImageFont.load_default()

    text_bbox = draw.textbbox((0,0), text, font=font)
    text_width = text_bbox[2] - text_bbox[0]
    text_height = text_bbox[3] - text_bbox[1]
    text_left = (size[0] - text_width) //2  
    text_top = icon_top  + icon.height + 30
    draw.text(
        (text_left, text_top),
        text, font=font, fill='black'
            )
    img.save(output_path)
    return output_path


def write_png(slide, shape, png_path):
    if not os.path.exists(png_path):
        return
    slide.shapes._spTree.remove(shape._element)
    slide.shapes.add_picture(png_path, shape.left, shape.top, shape.width, shape.height)
