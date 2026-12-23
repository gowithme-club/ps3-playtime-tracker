<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: تاريخك الكامل في الألعاب ضمن ملف تعريف واحد، من أجهزة PS5 وPS3 وSwitch المعدّلة ومن حسابات PlayStation وSteam وXbox وNintendo الرسمية" width="100%"></a>
</p>

<p align="center">
  <a href="../../README.md">English</a> ·
  <a href="README.ru.md" lang="ru">Русский</a> ·
  <a href="README.ja.md" lang="ja">日本語</a> ·
  <a href="README.fr.md" lang="fr">Français</a> ·
  <a href="README.es.md" lang="es">Español</a> ·
  <a href="README.de.md" lang="de">Deutsch</a> ·
  <a href="README.it.md" lang="it">Italiano</a> ·
  <a href="README.nl.md" lang="nl">Nederlands</a> ·
  <a href="README.pt.md" lang="pt">Português (Portugal)</a> ·
  <a href="README.ko.md" lang="ko">한국어</a> ·
  <a href="README.zh-Hant.md" lang="zh-Hant">繁體中文</a> ·
  <a href="README.zh-Hans.md" lang="zh-Hans">简体中文</a> ·
  <a href="README.fi.md" lang="fi">Suomi</a> ·
  <a href="README.sv.md" lang="sv">Svenska</a> ·
  <a href="README.da.md" lang="da">Dansk</a> ·
  <a href="README.nb.md" lang="nb">Norsk</a> ·
  <a href="README.pl.md" lang="pl">Polski</a> ·
  <a href="README.pt-BR.md" lang="pt-BR">Português (Brasil)</a> ·
  <a href="README.tr.md" lang="tr">Türkçe</a> ·
  <a href="README.cs.md" lang="cs">Čeština</a> ·
  <a href="README.hu.md" lang="hu">Magyar</a> ·
  <a href="README.el.md" lang="el">Ελληνικά</a> ·
  <a href="README.ro.md" lang="ro">Română</a> ·
  <a href="README.th.md" lang="th">ไทย</a> ·
  <a href="README.vi.md" lang="vi">Tiếng Việt</a> ·
  <a href="README.id.md" lang="id">Bahasa Indonesia</a> ·
  <a href="README.uk.md" lang="uk">Українська</a> ·
  <b>العربية</b>
</p>

<p align="center">
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="أحدث إصدار" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="جهاز PS3 يعمل بـ HEN أو CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="ترخيص MIT" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

متتبع homebrew مفتوح المصدر لوقت اللعب على جهاز PS3 يعمل بـ PS3HEN أو ببرنامج
نظام معدّل. يسجل وقت اللعب وجلسات اللعب وساعات اللعب والكؤوس، ويزامنها مع ملف
تعريفك على [gowithme.club](https://gowithme.club). لا حاجة إلى حساب PSN. حزمة
تثبيت واحدة تجهّز كل شيء وتربط الجهاز برمز QR.

**المتطلبات:** جهاز PS3 يعمل بـ CFW، أو بـ HFW مع PS3HEN، ومثبت عليه webMAN، وحساب مجاني على gowithme.club.<br>
**تم الاختبار على:** HFW 4.86–4.93 مع PS3HEN 3.0.3–3.6.0، وCFW مع Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="ملف تعريف على gowithme.club يعرض ألعاب PS3: 128 ساعة من وقت اللعب وعدد ساعات اللعب في كل لعبة" width="100%">
</p>

## الميزات

- كل جلسة لعب مع وقت بدايتها ونهايتها ومدتها، لألعاب الأقراص والقرص الصلب وPSN.
- الكؤوس، يقرأها من ملف التعريف على الجهاز دون PSN.
- حالة «يلعب الآن» مباشرة على ملف تعريفك؛ ويعرض XMB مدة لعبك.
- تنتظر التقارير على القرص الصلب، فلا تضيع إن انقطع الاتصال أو أُطفئ الجهاز؛ وتُحفظ الجلسة التي قطعها إطفاء الجهاز في منتصف اللعب.
- يبدأ مع تشغيل الجهاز ويعمل في الخلفية.
- التنبيهات وبرنامج التثبيت بـ 19 لغة، بحسب لغة الجهاز.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="إحصاءات ملف التعريف نفسه على PS3: الساعات والألعاب والكؤوس والكؤوس البلاتينية، وتقويم النشاط، والأرقام القياسية، والساعات حسب الشهر" width="100%">
</p>

## التثبيت

1. نزّل `gowithme.club_v<version>.pkg` من
   [أحدث إصدار](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   وثبّته عبر **Package Manager** في عمود الألعاب (Game)، من المجلد الرئيسي
   لذاكرة USB أو من `/dev_hdd0/packages`.
2. افتح **gowithme.club** في عمود الشبكة (Network) واختر **Link this PS3**. سيثبّت
   برنامج التثبيت الإضافة ويعرض رمزًا من ستة أرقام مع رمز QR.
3. امسح رمز QR بهاتفك، أو أدخل الرمز على
   [gowithme.club/ps3](https://gowithme.club/ps3). سجّل الدخول عبر Google أو
   Telegram أو Discord؛ يُنشأ حساب جديد عند أول تسجيل دخول. تبدأ الإضافة فورًا
   دون إعادة تشغيل الجهاز.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="برنامج التثبيت على الجهاز: «Link this console»، ورمز من ستة أرقام ورمز QR" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="برنامج التثبيت بعد الربط: «Console linked» ورمز QR لملف التعريف" width="49%">
</p>

لا حاجة إلى FTP ولا إلى كتابة ملف إعدادات. للتحديث، افتح
**gowithme.club** واختر **Update** عندما يعرض إصدارًا جديدًا؛ لا حاجة إلى إعادة
التشغيل. أما الإصدارات الأقدم من 1.3.0 فتُحدَّث يدويًا: ثبّت
`gowithme.club_v<version>.pkg` الجديد فوق القديم وافتحه. تبقى الإعدادات والجلسات
غير المرسلة محفوظة. لمزيد من المساعدة:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (بالإنجليزية).

## الأسئلة الشائعة

**كيف أتتبع وقت اللعب على جهاز PS3 يعمل بـ HEN أو CFW؟**
ثبّت `gowithme.club_v<version>.pkg` وافتحه، ثم اربط الجهاز بالرمز الذي يعرضه. ستظهر بعدها
الجلسات والساعات والكؤوس في ملف تعريفك.

**هل أحتاج إلى حساب PSN؟**
لا. يقرأ الكؤوس من ملف التعريف على الجهاز.

**هل يزامن الكؤوس مع PSN؟**
لا. يقرأ الكؤوس من ملف التعريف على الجهاز ويرسلها إلى gowithme.club، لا إلى PSN.

**هل يعمل مع PS3HEN؟**
نعم. تم اختباره على HFW 4.86–4.93 مع PS3HEN 3.0.3–3.6.0. ويعمل مع CFW بالطريقة نفسها.

**هل يبدأ تلقائيًا؟**
نعم. عند الربط تُضاف الإضافة إلى `/dev_hdd0/autoexec.bat` الذي يشغّله webMAN عند
الإقلاع؛ وتبقى الأسطر الأخرى في هذا الملف كما هي. على HEN تبدأ الإضافة بمجرد
تفعيل HEN.

**هل اكتمل التثبيت؟ وهل يعمل؟**
افتح **gowithme.club** في عمود الشبكة (Network) مرة أخرى: سيُظهر ما إذا كانت
الإضافة تعمل وما إذا كان الجهاز مرتبطًا.

**يتشارك عدة أشخاص جهاز PS3 واحدًا. هل هذه مشكلة؟**
لا. يُربط كل ملف تعريف على الجهاز على حدة ويحصل على إحصاءاته الخاصة: افتح
**gowithme.club** من ملف التعريف المطلوب وأدخل رمزه على
[gowithme.club/ps3](https://gowithme.club/ps3).

**هل يعمل دون اتصال بالإنترنت؟**
نعم. تنتظر التقارير على القرص الصلب وتُرسل فور اتصال الجهاز بالإنترنت.

**هل يحتسب وقت اللعب من قبل تثبيته؟**
لا. لا يحتفظ PS3 بسجل لوقت اللعب، لذا لا تُحتسب إلا الألعاب التي لُعبت والإضافة
تعمل.

**ماذا يرسل؟**
الـ title ID للعبة واسمها، ووقت بدء كل جلسة وانتهائها ومدتها، والكؤوس المفتوحة مع
أوقاتها، واسم ملف التعريف على الجهاز، وإصدار برنامج النظام وHEN أو Cobra، وإصدار
الإضافة، واسم الجهاز، ومعرّفًا مجهولًا للجهاز هو تجزئة لـ PSID. لا يُرسل PSID
نفسه أبدًا، ولا يُقرأ IDPS. وإلى أن يُربط الجهاز، لا يُرسل شيء سوى طلب الحصول
على رمز.

**كيف أزيله؟**
افتح **gowithme.club**، واضغط R1 لفتح Settings، ثم اختر **Remove the tracker**.
يُحذف سطرها من `autoexec.bat`، ويبقى باقي الملف كما هو. يمكنك إلغاء ربط الجهاز
من إعداداتك على gowithme.club. إذا لم يبدأ XMB بعد إعادة التشغيل، فراجع
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (بالإنجليزية).

## البناء من المصدر

تُبنى الإضافة وبرنامج التثبيت كلاهما باستخدام Cell SDK 4.75 من Sony، فأدوات
PSL1GHT المفتوحة لا تستطيع بناء ملف PRX. هذه الحزمة مغلقة المصدر وغير مضمّنة.

```bash
make test-host       # اختبارات على الحاسوب، دون الحاجة إلى جهاز
make vm              # آلة افتراضية x86_64 مع Cell SDK من sdk/cell
make signing-tools   # scetool، يُبنى من المصدر
make sprx            # الإضافة
make pkg             # برنامج التثبيت والإضافة بداخله
```

## منصات أخرى

- **أجهزة معدّلة:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **حسابات رسمية:** PlayStation · Steam · Xbox · Nintendo · Discord، على [gowithme.club](https://gowithme.club)

## الدعم

راسلنا عبر [دعم Telegram](https://t.me/gowithme_club_support) أو
[المشكلات على GitHub](https://github.com/gowithme-club/ps3-playtime-tracker/issues)،
ونرحب بطلبات pull request.

## الترخيص

‏[MIT](../../LICENSE).

برنامج homebrew غير رسمي، غير تابع لشركة Sony Interactive Entertainment ولا
معتمد منها. PlayStation وPS3 علامتان تجاريتان لمالكيهما.
