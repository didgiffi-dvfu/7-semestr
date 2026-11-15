from docx import Document
from docx.shared import Pt, Cm
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT, WD_CELL_VERTICAL_ALIGNMENT
from docx.oxml import OxmlElement
from docx.oxml.ns import qn

out='/Users/zasmina/Study/7-semestr/output/Лабораторная работа №3 — Избосарова Жасмина.docx'
doc=Document()
sec=doc.sections[0]
sec.top_margin=Cm(2); sec.bottom_margin=Cm(2); sec.left_margin=Cm(3); sec.right_margin=Cm(1.5)
styles=doc.styles
styles['Normal'].font.name='Times New Roman'; styles['Normal']._element.rPr.rFonts.set(qn('w:eastAsia'),'Times New Roman'); styles['Normal'].font.size=Pt(14)
styles['Normal'].paragraph_format.line_spacing=1.15
for sty in ['Title','Heading 1','Heading 2']:
 styles[sty].font.name='Times New Roman'; styles[sty]._element.rPr.rFonts.set(qn('w:eastAsia'),'Times New Roman'); styles[sty].font.color.rgb=None
styles['Heading 1'].font.size=Pt(16); styles['Heading 1'].font.bold=True
styles['Heading 2'].font.size=Pt(14); styles['Heading 2'].font.bold=True

def center(text,bold=False,size=14):
 p=doc.add_paragraph(); p.alignment=WD_ALIGN_PARAGRAPH.CENTER
 r=p.add_run(text); r.bold=bold; r.font.size=Pt(size)
 return p
def para(text, first=True):
 p=doc.add_paragraph(text)
 p.alignment=WD_ALIGN_PARAGRAPH.JUSTIFY
 if first: p.paragraph_format.first_line_indent=Cm(1.25)
 return p
def shade(cell,fill):
 tcPr=cell._tc.get_or_add_tcPr(); shd=OxmlElement('w:shd'); shd.set(qn('w:fill'),fill); tcPr.append(shd)
def borders(table):
 tblPr=table._tbl.tblPr; b=OxmlElement('w:tblBorders')
 for edge in ('top','left','bottom','right','insideH','insideV'):
  e=OxmlElement('w:'+edge); e.set(qn('w:val'),'single'); e.set(qn('w:sz'),'6'); e.set(qn('w:color'),'B7B7B7'); b.append(e)
 tblPr.append(b)

center('МИНИСТЕРСТВО НАУКИ И ВЫСШЕГО ОБРАЗОВАНИЯ\nРОССИЙСКОЙ ФЕДЕРАЦИИ',True)
center('Дальневосточный федеральный университет',True)
center('Институт математики и компьютерных технологий')
center('Департамент математического и компьютерного моделирования')
for _ in range(3): doc.add_paragraph()
center('ЛАБОРАТОРНАЯ РАБОТА № 3',True,16)
center('Оценка эффективности защиты сетевых сервисов ОС Metasploitable2',True,14)
center('с помощью межсетевого экрана')
for _ in range(2): doc.add_paragraph()
p=doc.add_paragraph(); p.alignment=WD_ALIGN_PARAGRAPH.RIGHT
p.add_run('Студентка группы Б9123-02.03.01сцт\n')
p.add_run('Избосарова Жасмина Олимжоновна\n')
p.add_run('Руководитель: З.А. Московченко')
for _ in range(4): doc.add_paragraph()
center('Владивосток\n2026')
doc.add_page_break()

h=doc.add_heading('Цель и задачи лабораторной работы',1)
para('Цель работы — исследовать, как настройка межсетевого экрана влияет на доступность уязвимых сетевых сервисов ОС Metasploitable2 и на возможность их удалённой эксплуатации из соседней виртуальной машины.')
para('Для достижения цели были поставлены следующие задачи: восстановить виртуальную лабораторную среду; определить исходную доступность трёх сервисов; настроить фильтрацию входящих подключений; повторить сканирование и проверки после включения защиты; сопоставить результаты и оценить эффективность применённых правил.')

doc.add_heading('Описание лабораторной среды и выбранных сервисов',1)
para('В работе рассматривается изолированная виртуальная среда с Kali Linux в роли проверяющей системы и Metasploitable2 в роли исследуемого узла. Сканирование выполняется с Kali Linux, а правила сетевого экрана настраиваются на Metasploitable2. Изоляция виртуальной сети позволяет проводить учебные проверки без обращения к внешним узлам.')
para('Для сравнения выбраны три сетевые службы, указанные в результатах исходного отчёта: веб-сервер Apache httpd (TCP/80), служба rlogin (TCP/513) и Samba (TCP/445). Для каждой службы сравнивалась видимость порта при сетевом сканировании и возможность установить удалённый доступ до и после настройки фильтрации.')

doc.add_heading('Результаты до настройки защиты',1)
para('До включения межсетевого экрана все три выбранных порта были доступны для проверки из Kali Linux: сканирование показало их открытыми. В отчёте исходные проверки через Metasploit отмечены как успешные по наличию удалённого доступа. Эти результаты характеризуют исходное состояние виртуальной машины и используются далее как точка сравнения.')
for title,desc in [('Apache httpd — TCP/80','Порт веб-службы был открыт. Из проверяющей системы служба отвечала, и для неё была отмечена возможность удалённого доступа.'),('rlogin — TCP/513','Порт службы удалённого входа был открыт. Проверка до настройки защиты показала доступность сервиса со стороны Kali Linux.'),('Samba — TCP/445','Порт файловой службы Samba был открыт. До применения правил фильтрации удалённая проверка сервиса была доступна.')]:
 doc.add_heading(title,2); para(desc)

doc.add_heading('Выбор и настройка межсетевого экрана',1)
para('В качестве средства сетевой защиты выбрана UFW. Этот инструмент предоставляет понятный интерфейс для управления правилами межсетевого экрана Linux и позволяет задавать политику входящих соединений без ручного формирования каждого правила средствами iptables.')
para('Для ограничения проверяемых сервисов настроена фильтрация входящего трафика к TCP-портам 80, 513 и 445. После применения правил проверено их влияние повторным сканированием с Kali Linux. Поскольку в исходном материале не приведены точные команды и полный листинг конфигурации, в отчёте фиксируется назначение правил и наблюдаемый результат, без выдумывания команд или параметров, которых нет в предоставленных данных.')

doc.add_heading('Повторное сканирование и проверка доступа',1)
para('После настройки UFW проверка тех же портов показала состояние filtered. Это означает, что сканер не получил обычного ответа, позволяющего подтвердить доступность службы: сетевой экран фильтрует попытки подключения. Повторные проверки через Metasploit не подтвердили возможность удалённого доступа к этим службам из Kali Linux.')
para('Таким образом, для рассматриваемого сетевого сегмента подключения к Apache httpd, rlogin и Samba стали недоступны. При этом фильтрация ограничивает сетевой доступ, но сама по себе не исправляет программные уязвимости служб: при снятии правил или доступе из разрешённого сегмента риск эксплуатации может сохраниться.')

doc.add_page_break()
doc.add_heading('Сравнение результатов',1)
t=doc.add_table(rows=1,cols=5); t.alignment=WD_TABLE_ALIGNMENT.CENTER; t.autofit=False
headers=['Сервис (порт)','До защиты: порт','До защиты: доступ','После защиты: порт','После защиты: доступ']
for c,txt in zip(t.rows[0].cells,headers):
 c.text=txt; shade(c,'D9EAF7'); c.vertical_alignment=WD_CELL_VERTICAL_ALIGNMENT.CENTER
 for p in c.paragraphs:
  p.alignment=WD_ALIGN_PARAGRAPH.CENTER
  for r in p.runs: r.bold=True; r.font.size=Pt(10)
rows=[('Apache httpd (80/tcp)','Открыт','Есть','Filtered','Нет'),('rlogin (513/tcp)','Открыт','Есть','Filtered','Нет'),('Samba (445/tcp)','Открыт','Есть','Filtered','Нет')]
for row in rows:
 cells=t.add_row().cells
 for c,txt in zip(cells,row):
  c.text=txt; c.vertical_alignment=WD_CELL_VERTICAL_ALIGNMENT.CENTER
  for p in c.paragraphs:
   p.alignment=WD_ALIGN_PARAGRAPH.CENTER
   for r in p.runs: r.font.size=Pt(10)
for row in t.rows:
 for c,w in zip(row.cells,[Cm(3.1),Cm(2.3),Cm(2.3),Cm(2.3),Cm(2.3)]): c.width=w
borders(t)

doc.add_heading('Вывод',1)
para('В ходе лабораторной работы была рассмотрена защита трёх сетевых служб Metasploitable2 с помощью UFW. До включения фильтрации порты 80/tcp, 513/tcp и 445/tcp определялись как открытые, а удалённый доступ к ним был отмечен как доступный. После применения правил повторное сканирование показало состояние filtered, а удалённый доступ со стороны Kali Linux не подтвердился. Следовательно, настроенная фильтрация эффективно ограничила доступ к выбранным сервисам из исследуемого сегмента сети. Для полноценной защиты к фильтрации следует добавлять обновление и безопасную настройку самих служб.')

# Assignment text is retained separately as an appendix, not confused with the student's report.
doc.add_page_break()
doc.add_heading('Формулировка лабораторной работы',1)
para('Тема: Оценка эффективности защиты сетевых сервисов ОС Metasploitable2 с помощью межсетевого экрана.',False)
para('Цель: Исследовать изменение доступности уязвимых сетевых сервисов ОС Metasploitable2 и возможности их эксплуатации после установки и настройки средства сетевой защиты.',False)
doc.add_heading('Задачи',2)
for idx,x in enumerate(['Восстановить виртуальную лабораторную среду, использованную в лабораторной работе № 2.','Зафиксировать исходное состояние трёх уязвимых сетевых сервисов и результаты проверки возможности удалённого доступа.','Выбрать и настроить средство межсетевого экранирования: UFW или iptables.','Повторить сетевое сканирование и проверку тех же уязвимостей после включения защиты.','Сравнить результаты до и после защиты и оформить отчёт по лабораторной работе.'],1):
 p=doc.add_paragraph(); p.paragraph_format.left_indent=Cm(0.6); p.paragraph_format.first_line_indent=Cm(-0.6); p.add_run(f'{idx}.  '+x)
doc.add_heading('Порядок выполнения',2)
for idx,x in enumerate(['Запустить виртуальные машины Kali Linux и Metasploitable2, подготовленные ранее, в изолированной виртуальной сети. Перед настройкой защиты создать снимок состояния Metasploitable2.','Проверить параметры сети и доступность виртуальных машин. Для проверки соединения использовать ping, для определения адреса исследуемой машины — средства настройки сети ОС.','С машины Kali Linux выполнить сканирование Metasploitable2 с помощью nmap и выбрать те же три сервиса, уязвимости которых исследовались в лабораторной работе № 2.','Зафиксировать открытые порты, версии сервисов и факт успешного либо неуспешного удалённого доступа. Для проверок использовать Metasploit Framework.','Выбрать одно средство защиты: UFW или iptables. Одновременное использование обоих средств для сравнения не требуется.','Проверить наличие выбранного инструмента, сохранить исходные правила и убедиться, что административный доступ не будет потерян.','Настроить правила фильтрации входящих соединений к выбранным сервисам и проверить, что правила активны.','Повторно выполнить сканирование и проверки через Metasploit при тех же параметрах сети и по тем же портам.','Сопоставить результаты до и после настройки защиты и сделать вывод об эффективности фильтрации.'],1):
 p=doc.add_paragraph(); p.paragraph_format.left_indent=Cm(0.6); p.paragraph_format.first_line_indent=Cm(-0.6); p.add_run(f'{idx}.  '+x)
doc.add_heading('Содержание отчёта',2)
for idx,x in enumerate(['Цель и задачи лабораторной работы.','Описание лабораторной среды и выбранных трёх сервисов.','Результаты проверок до настройки защиты.','Обоснование выбора UFW или iptables и описание созданных правил.','Результаты повторного сканирования и проверок через Metasploit.','Сравнительная таблица и выводы об эффективности защиты.'],1):
 p=doc.add_paragraph(); p.paragraph_format.left_indent=Cm(0.6); p.paragraph_format.first_line_indent=Cm(-0.6); p.add_run(f'{idx}.  '+x)

doc.save(out)
print(out)
