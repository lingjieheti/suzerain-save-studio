using System;
using System.Globalization;
using Il2CppInterop.Runtime.Attributes;
using UnityEngine;
using UnityEngine.UI;

namespace SuzerainSaveStudio.Live
{
    public sealed class LivePanel : MonoBehaviour
    {
        private const float MaxWidth = 526, MinWidth = 316, Height = 430, Inset = 17;
        private static readonly string[] ThemeControls = { "theme-paper", "theme-forest", "theme-fjord", "theme-midnight" };
        private static readonly int[] Steps = { -5, -1, 1, 5 };
        private static readonly string[] StepLabels = { "-5", "-1", "+1", "+5" };
        private int appearance = PanelAppearance.Fjord, styledAppearance = -1;
        private PanelAppearance palette = PanelAppearance.Choices[PanelAppearance.Fjord];
        private enum Feedback { Info, Success, Warning }

        private bool visible, hotkeyHeld, chinese, hintsEnabled, glass;
        private readonly ChoiceHover choiceHover = new ChoiceHover();
        private Snapshot snapshot;
        private string key = "", draft = "", noticeZh = "", noticeEn = "";
        private bool confirming, draftEdited;
        private Snapshot previewBasis;
        private LiveField stepBasis;
        private float nextPollAt;
        private int proposed, original;
        private float width;
        private Feedback feedback;
        private string focused = "", activate = "";
        private GUIStyle title, number, comparison, fieldName, body, caption, rightCaption, action, primaryAction, themeLabel, input;
        private GameObject pointerCanvas;
        private RectTransform pointerTarget;
        private int targetWidth, targetHeight;

        public LivePanel(IntPtr ptr) : base(ptr) { }

        public void Awake()
        {
            LoadPreferences();
            var lang = Application.systemLanguage;
            chinese = PanelPreferences.ReadChinese(lang == SystemLanguage.Chinese || lang == SystemLanguage.ChineseSimplified ||
                      lang == SystemLanguage.ChineseTraditional);
        }

        public void OnApplicationFocus(bool focused)
        {
            if (!focused) { hotkeyHeld = false; choiceHover.Reset(); }
            else LoadPreferences();
        }

        [HideFromIl2Cpp]
        private void LoadPreferences()
        {
            hintsEnabled = PanelPreferences.ReadChoiceHints();
            glass = PanelPreferences.ReadGlassEffects();
            appearance = PanelPreferences.ReadAppearance();
            palette = PanelAppearance.Choices[appearance];
        }

        public void OnDestroy()
        {
            if (pointerCanvas != null) UnityEngine.Object.Destroy(pointerCanvas);
            PanelAppearance.ReleaseTextures();
        }

        public void OnDisable() { choiceHover.Reset(); ClosePanel(); }

        [HideFromIl2Cpp]
        private void ClosePanel()
        {
            visible = false;
            confirming = false;
            focused = "";
            if (pointerCanvas != null) pointerCanvas.SetActive(false);
        }

        [HideFromIl2Cpp]
        private void SyncPointerTarget(Rect area, float scale)
        {
            // IMGUI consumes its own events; the game's EventSystem raycasts separately.
            if (pointerCanvas == null)
            {
                pointerCanvas = new GameObject("Suzerain Save Studio - pointer canvas");
                try
                {
                    pointerCanvas.SetActive(false);
                    UnityEngine.Object.DontDestroyOnLoad(pointerCanvas);
                    var canvas = pointerCanvas.AddComponent<Canvas>();
                    canvas.renderMode = RenderMode.ScreenSpaceOverlay;
                    canvas.sortingOrder = short.MaxValue;
                    pointerCanvas.AddComponent<GraphicRaycaster>();
                    var target = new GameObject("Panel");
                    target.transform.SetParent(pointerCanvas.transform, false);
                    var image = target.AddComponent<Image>();
                    image.color = Color.clear;
                    image.raycastTarget = true;
                    image.canvasRenderer.cullTransparentMesh = false;
                    pointerTarget = image.rectTransform;
                    var topLeft = new Vector2(0, 1);
                    pointerTarget.anchorMin = pointerTarget.anchorMax = pointerTarget.pivot = topLeft;
                    targetWidth = targetHeight = 0;
                }
                catch
                {
                    ClosePanel();
                    UnityEngine.Object.Destroy(pointerCanvas);
                    pointerCanvas = null;
                    throw;
                }
            }
            if (targetWidth != Screen.width || targetHeight != Screen.height)
            {
                pointerTarget.anchoredPosition = new Vector2(area.x * scale, -area.y * scale);
                pointerTarget.sizeDelta = new Vector2(area.width * scale, area.height * scale);
                targetWidth = Screen.width;
                targetHeight = Screen.height;
            }
            if (!pointerCanvas.activeSelf) pointerCanvas.SetActive(true);
        }

        public void OnGUI()
        {
            var ev = Event.current;
            if (ev == null) return;
            if (ev.rawType == EventType.KeyUp && ev.keyCode == KeyCode.F8) hotkeyHeld = false;
            if (ev.type == EventType.KeyDown && ev.keyCode == KeyCode.F8 && ev.control && !ev.alt && !ev.shift)
            {
                if (!hotkeyHeld) {
                    hotkeyHeld = true;
                    if (!visible) {
                        visible = true;
                        LoadPreferences();
                        Refresh();
                    }
                    else ClosePanel();
                }
                ev.Use();
            }
            choiceHover.OnGUI(hintsEnabled && !visible, chinese, palette, glass);
            if (!visible) return;
            if (ev.type == EventType.KeyDown && ev.keyCode == KeyCode.Escape)
            {
                if (confirming) { confirming = false; focused = "value"; GUI.FocusControl("value"); }
                else ClosePanel();
                ev.Use();
                if (!visible) return;
            }
            if (ev.type == EventType.Layout && Time.realtimeSinceStartup >= nextPollAt) Poll();

            if (Screen.width <= 0 || Screen.height <= 0) return;
            float scale = Math.Min(Math.Max(1f, Math.Min(1.8f, Screen.height / 900f)),
                Math.Min(Screen.width / (MinWidth+16), Screen.height / (Height+16)));
            width = Math.Min(MaxWidth, Screen.width/scale-16);
            var area = new Rect(Math.Max(8f,Screen.width/scale-width-16),8,width,Height);
            SyncPointerTarget(area, scale);
            var previousMatrix = GUI.matrix;
            int previousDepth = GUI.depth;
            var previousColor = GUI.color;
            var previousContent = GUI.contentColor;
            var previousBackground = GUI.backgroundColor;
            bool previousEnabled = GUI.enabled;
            try
            {
                GUI.matrix = Matrix4x4.Scale(new Vector3(scale,scale,1f));
                GUI.depth = -850;
                GUI.color = Color.white;
                GUI.contentColor = Color.white;
                GUI.backgroundColor = Color.white;
                GUI.enabled = true;
                EnsureStyles();
                GUI.BeginGroup(area);
                try { Keyboard(ev); DrawPanel(); }
                finally { GUI.EndGroup(); }
                if ((ev.isMouse || ev.type == EventType.ScrollWheel) && area.Contains(ev.mousePosition)) ev.Use();
            }
            finally
            {
                activate = "";
                GUI.matrix = previousMatrix;
                GUI.depth = previousDepth;
                GUI.color = previousColor;
                GUI.contentColor = previousContent;
                GUI.backgroundColor = previousBackground;
                GUI.enabled = previousEnabled;
            }
        }

        [HideFromIl2Cpp]
        private string T(string zh, string en) { return chinese ? zh : en; }

        [HideFromIl2Cpp]
        private string FieldName(string id)
        {
            switch (id)
            {
                case "BaseGame.GovernmentBudget": return T("政府预算","Government budget");
                case "BaseGame.PersonalWealth": return T("个人财富","Personal wealth");
                case "RiziaDLC.Resources_Budget": return T("王国预算","Royal budget");
                case "RiziaDLC.Resources_Authority": return T("权威","Authority");
                case "RiziaDLC.Resources_Energy": return T("能源","Energy");
                case LiveGame.TvBudget: return T("电视台预算","TV budget");
                case LiveGame.Wealth: return T("个人财富","Personal wealth");
                case LiveGame.Stress: return T("压力","Stress");
                default: return id;
            }
        }

        [HideFromIl2Cpp]
        private void Select(LiveField field)
        {
            key = field == null ? "" : field.Key;
            draft = field == null ? "" : field.Value.ToString(CultureInfo.InvariantCulture);
            draftEdited = false;
            confirming = false;
            previewBasis = null;
            stepBasis = null;
            focused = "";
            GUI.FocusControl("");
        }

        [HideFromIl2Cpp]
        private void Refresh()
        {
            nextPollAt = Time.realtimeSinceStartup + 1f;
            snapshot = null;
            confirming = false;
            try
            {
                snapshot = LiveGame.Read();
                var field = snapshot?.Find(key);
                if (field == null && snapshot != null && snapshot.Fields.Count > 0) field = snapshot.Fields[0];
                Select(field);
                if (snapshot?.CanEdit == true)
                    Notice("已从当前游戏读取。","Read from the current game.",snapshot.Status);
                else Notice("","");
            }
            catch (Exception error)
            {
                Select(null);
                Notice("读取失败。","Read failed.",error.Message,Feedback.Warning);
            }
        }

        [HideFromIl2Cpp]
        private void Poll()
        {
            nextPollAt = Time.realtimeSinceStartup + 1f;
            var previous = snapshot;
            var latest = LiveGame.Read();
            var field = latest?.Find(key);
            snapshot = latest;
            if (previous != null && previous.SameSession(latest) && field != null)
            {
                if (stepBasis != null && (stepBasis.Value != field.Value || stepBasis.Minimum != field.Minimum || stepBasis.Cap != field.Cap))
                {
                    Select(field);
                    Notice("数值或上限已变化，请重新调整。","Value or cap changed. Adjust again.","",Feedback.Warning);
                    return;
                }
                // A running game can spend resources while this panel is open.
                // Keep a user's input and the exact snapshot on which they previewed.
                if (!draftEdited && !confirming)
                    draft = field.Value.ToString(CultureInfo.InvariantCulture);
                return;
            }
            if (previous?.CanEdit != true && latest?.CanEdit != true) return;
            if (field == null && latest?.Fields.Count > 0) field = latest.Fields[0];
            Select(field);
            Notice("游戏状态已更新。","Game state updated.");
        }

        [HideFromIl2Cpp]
        private void Notice(string zh, string en, string details = "", Feedback tone = Feedback.Info)
        {
            feedback = tone;
            if (!String.IsNullOrEmpty(details))
            {
                int split = details.IndexOf(" / ",StringComparison.Ordinal);
                zh += " " + (split < 0 ? details : details.Substring(0,split));
                en += " " + (split < 0 ? details : details.Substring(split+3));
            }
            noticeZh = zh; noticeEn = en;
        }

        [HideFromIl2Cpp]
        private void Adjust(LiveField field, int delta)
        {
            if (!int.TryParse(draft,NumberStyles.Integer,CultureInfo.InvariantCulture,out var start))
            {
                Notice("请输入有效的整数。","Enter a valid whole number.","",Feedback.Warning);
                return;
            }
            if (!LiveAdjustment.TryStep(field,start,delta,out var next))
            {
                Notice("数值超出该资源的可用范围。","The number is outside this resource’s range.","",Feedback.Warning);
                return;
            }
            draft = next.ToString(CultureInfo.InvariantCulture);
            draftEdited = next != field.Value;
            stepBasis = draftEdited ? field : null;
            Notice("","");
        }

        [HideFromIl2Cpp]
        private void Preview(LiveField field)
        {
            if (field == null || snapshot == null || !snapshot.CanEdit) return;
            if (!int.TryParse(draft,NumberStyles.Integer,CultureInfo.InvariantCulture,out proposed)) {
                Notice("请输入有效的整数。","Enter a valid whole number.","",Feedback.Warning); return;
            }
            if (proposed == field.Value) { Notice("新值与当前值相同。","The value is unchanged."); return; }
            if (!LiveAdjustment.InRange(field,proposed)) {
                Notice("数值超出该资源的可用范围。","The number is outside this resource’s range.","",Feedback.Warning); return;
            }
            original = field.Value;
            previewBasis = snapshot;
            confirming = true;
            focused = "cancel";
            Notice("","");
            GUI.FocusControl("");
        }

        [HideFromIl2Cpp]
        private void Confirm()
        {
            if (!confirming) return;
            confirming = false;
            var expected = previewBasis;
            var writeKey = key;
            bool accepted = false;
            string reason = "";
            try { accepted = LiveGame.TrySet(expected,writeKey,proposed,out reason); }
            catch (Exception error) { reason = error.Message; }
            Refresh();
            var actual = snapshot?.Find(writeKey);
            if (!accepted) {
                Notice("未确认写入。","Write unconfirmed.",reason,Feedback.Warning);
            } else if (expected != null && expected.SameSession(snapshot) &&
                       actual != null && actual.Value == proposed) {
                Notice("回读确认已写入 "+proposed+"。","Verified in game: "+proposed+".","",Feedback.Success);
            } else {
                string read = actual == null ? "—" : actual.Value.ToString(CultureInfo.InvariantCulture);
                Notice("写入后未能验证。回读值 "+read+"。","Could not verify the write. Read-back value: "+read+".","",Feedback.Warning);
            }
        }

        [HideFromIl2Cpp]
        private void Keyboard(Event ev)
        {
            if (ev.type != EventType.KeyDown || ev.alt || ev.control) return;
            if (ev.keyCode == KeyCode.Tab)
            {
                var order = new System.Collections.Generic.List<string> { "language", "close", "refresh" };
                if (confirming) { order.Add("cancel"); order.Add("confirm"); }
                else if (snapshot?.CanEdit == true)
                {
                    foreach (var field in snapshot.Fields) order.Add(field.Key);
                    order.Add("value");
                    order.AddRange(StepLabels);
                    order.Add("preview");
                }
                order.AddRange(ThemeControls);
                order.Add("choice-hints");
                int index = order.IndexOf(focused);
                if (index < 0) index = ev.shift ? 0 : -1;
                focused = order[(index+(ev.shift?-1:1)+order.Count)%order.Count];
                GUI.FocusControl(focused == "value" ? "value" : "");
                ev.Use();
                return;
            }
            bool enter = ev.keyCode == KeyCode.Return || ev.keyCode == KeyCode.KeypadEnter;
            if ((enter || (ev.keyCode == KeyCode.Space && focused != "value")) && focused != "")
            {
                activate = focused == "value" ? "preview" : focused;
                ev.Use();
            }
        }

        [HideFromIl2Cpp]
        private void EnsureStyles()
        {
            if (styledAppearance == appearance) return;
            if (title == null)
            {
                // In this Unity player OS-created Fonts can fail TextCore's conversion,
                // leaving text and alignment from the previous control. The GUISkin
                // supplies a working font and its English/Chinese glyph fallback.
                title = Style(24);
                title.fontStyle = FontStyle.Bold;
                number = Style(26);
                comparison = Style(24);
                fieldName = Style(14);
                body = Style(15);
                caption = Style(13);
                caption.wordWrap = true;
                rightCaption = Style(13,TextAnchor.MiddleRight);
                action = Style(14,TextAnchor.MiddleCenter);
                primaryAction = Style(14,TextAnchor.MiddleCenter);
                primaryAction.fontStyle = FontStyle.Bold;
                themeLabel = Style(13,TextAnchor.MiddleCenter);
                input = Style(20);
                input.padding = new RectOffset(9,8,0,0);
                input.contentOffset = Vector2.zero;
            }
            SetInk(title,palette.Text);
            SetInk(number,palette.Text);
            SetInk(comparison,palette.Text);
            SetInk(body,palette.Text);
            SetInk(action,palette.Text);
            SetInk(input,palette.Text);
            SetInk(themeLabel,palette.Text);
            SetInk(fieldName,palette.Muted);
            SetInk(caption,palette.Muted);
            SetInk(rightCaption,palette.Muted);
            SetInk(primaryAction,palette.OnAccent);
            styledAppearance = appearance;
        }

        [HideFromIl2Cpp]
        private static GUIStyle Style(int size,TextAnchor align = TextAnchor.MiddleLeft)
        {
            var style = new GUIStyle();
            style.fontSize = size;
            style.alignment = align;
            style.clipping = TextClipping.Clip;
            return style;
        }

        [HideFromIl2Cpp]
        private static void SetInk(GUIStyle style,Color color)
        {
            style.normal.textColor = color;
            style.hover.textColor = color;
            style.active.textColor = color;
            style.focused.textColor = color;
        }

        [HideFromIl2Cpp]
        private static void Fill(Rect r,Color fill,float radius = 0)
        {
            GUI.DrawTexture(r,Texture2D.whiteTexture,ScaleMode.StretchToFill,true,0,fill,0,radius);
        }

        [HideFromIl2Cpp]
        private static void PaperBox(Rect r,Color fill,Color edge,float radius,int border = 1)
        {
            Fill(r,edge,radius);
            Fill(new Rect(r.x+border,r.y+border,r.width-2*border,r.height-2*border),fill,
                Math.Max(0,radius-border));
        }

        [HideFromIl2Cpp]
        private bool Press(Rect rect,string id,string text,GUIStyle style)
        {
            if (Event.current.type == EventType.MouseDown && rect.Contains(Event.current.mousePosition))
            {
                focused = id;
                GUI.FocusControl("");
            }
            bool hit = GUI.Button(rect,text,style);
            return hit || activate == id;
        }

        [HideFromIl2Cpp]
        private bool Button(Rect r,string id,string text,bool primary = false,bool quiet = false)
        {
            bool hovered = r.Contains(Event.current.mousePosition);
            bool focus = focused == id;
            Color face = primary ? (hovered ? palette.AccentHover : palette.Accent) : (hovered ? palette.Hover : palette.Surface);
            if (!quiet || focus || hovered)
                PaperBox(r,face,focus ? palette.Text : (primary || quiet ? face : palette.Border),r.height/2,focus ? 2 : 1);
            return Press(r,id,text,primary ? primaryAction : action);
        }

        [HideFromIl2Cpp]
        private string LocalStatus(string status)
        {
            if (String.IsNullOrEmpty(status)) return "";
            int split = status.IndexOf(" / ", StringComparison.Ordinal);
            return split < 0 ? status : chinese ? status.Substring(0,split) : status.Substring(split+3);
        }

        [HideFromIl2Cpp]
        private void DrawPanel()
        {
            float content = width-2*Inset;
            bool ready = snapshot?.CanEdit == true;
            string campaignName = snapshot?.Story switch
            {
                "StoryPack_Main" => T("索德兰","Sordland"),
                "StoryPack_Rizia" => T("里奇亚","Rizia"),
                LiveGame.NeutralLens => T("中立镜头","The Neutral Lens"),
                _ => ""
            };
            palette.DrawGlass(new Rect(0,0,width,Height),18,1,glass);
            GUI.Label(new Rect(Inset,10,content-129,37),T("实时编辑","Live editor"),title);
            palette.DrawGlass(new Rect(width-Inset-135,13,135,33),16,1,glass,rail:true);
            if (Button(new Rect(width-Inset-133,15,70,29),"language",T("English","简体中文"),quiet:true))
            {
                chinese = !chinese;
                if (!PanelPreferences.WriteChinese(chinese))
                    Notice("界面语言已切换，本次选择未能保存。","Language changed for this session only.","",Feedback.Warning);
            }
            if (Button(new Rect(width-Inset-57,15,57,29),"close",T("关闭","Close"),quiet:true))
            {
                ClosePanel(); return;
            }
            string campaign = campaignName.Length > 0
                ? campaignName+
                    "  ·  "+T("回合 ","Turn ")+snapshot.Turn+"  ·  "+T("步骤 ","Step ")+snapshot.Step
                : T("等待战役","Waiting for a campaign");
            var opinion = snapshot?.PublicOpinion;
            float metadataTop = opinion.HasValue ? 45 : 49;
            Fill(new Rect(Inset,metadataTop+10,7,7),ready ? palette.Success : palette.Muted,3.5f);
            DrawFittedLabel(new Rect(Inset+14,metadataTop,content-97,26),campaign,caption);
            if (Button(new Rect(width-Inset-74,metadataTop,74,26),"refresh",T("刷新","Refresh"),quiet:true)) Refresh();
            if (opinion.HasValue)
            {
                string score = opinion.Value.ToString("G12",CultureInfo.InvariantCulture);
                DrawFittedLabel(new Rect(Inset+14,71,content-14,16),
                    T("民意分值  ","Public opinion score  ")+score,caption);
            }
            bool hasFields = snapshot != null && snapshot.Fields.Count > 0;
            if (hasFields) DrawFields(content,ready);
            if (!ready || !hasFields)
            {
                float top = hasFields ? 171 : 96;
                PaperBox(new Rect(Inset,top,content,280-top),palette.Surface,palette.Border,13);
                GUI.Label(new Rect(Inset+14,top+9,content-28,30),
                    hasFields ? T("只读","Read only") : T("当前没有可编辑的战役","No editable campaign"),body);
                string detail = LocalStatus(snapshot?.Status);
                GUI.Label(new Rect(Inset+14,top+41,content-28,48),
                    detail != "" ? detail : T("请先载入战役存档。","Load a campaign save."),caption);
            }
            else if (snapshot.Find(key) is LiveField selected) DrawEditor(selected,content);
            DrawFooter(content);
        }

        [HideFromIl2Cpp]
        private void DrawFields(float content,bool ready)
        {
            int count = snapshot.Fields.Count;
            const float margin = 3;
            float cell = (content-2*margin)/count;
            palette.DrawGlass(new Rect(Inset,88,content,74),15,1,glass,rail:true);
            for (int i=0;i<count;i++)
            {
                var field = snapshot.Fields[i];
                Rect r = new Rect(Inset+margin+i*cell,91,cell,68);
                bool selected = field.Key == key;
                bool enabled = !confirming && ready;
                bool focus = enabled && focused == field.Key;
                if (selected || focus || (enabled && r.Contains(Event.current.mousePosition)))
                    PaperBox(r,palette.Surface,focus ? palette.Text : palette.Border,12,focus ? 2 : 1);
                if (selected)
                {
                    Fill(new Rect(r.x+11,r.y+r.height-5,23,2),palette.Accent,1);
                }
                if (enabled && Press(r,field.Key,"",action) && !selected)
                {
                    Select(field);
                    focused = field.Key;
                    Notice("","");
                }
                var nameRect = new Rect(r.x+10,r.y+5,r.width-20,22);
                var name = FieldName(field.Key);
                if (nameRect.width < 136) DrawFittedLabel(nameRect,name,fieldName);
                else GUI.Label(nameRect,name,fieldName);
                DrawFittedLabel(new Rect(r.x+10,r.y+27,r.width-18,33),field.Value.ToString(CultureInfo.InvariantCulture),number);
            }
        }

        [HideFromIl2Cpp]
        private static void DrawFittedLabel(Rect rect,string value,GUIStyle style)
        {
            int normalSize = style.fontSize;
            if (value.Length > 5)
            {
                float measured = style.CalcSize(new GUIContent(value)).x;
                if (measured > rect.width)
                    style.fontSize = Math.Max(11,(int)(normalSize*rect.width/measured));
            }
            GUI.Label(rect,value,style);
            style.fontSize = normalSize;
        }

        [HideFromIl2Cpp]
        private void DrawEditor(LiveField selected,float content)
        {
            PaperBox(new Rect(Inset,170,content,110),palette.Surface,confirming ? palette.Accent : palette.Border,13);
            float x = Inset+13, inside = content-26;
            if (confirming)
            {
                GUI.Label(new Rect(x,178,inside,24),T("确认修改","Confirm change")+"  ·  "+FieldName(key),body);
                DrawFittedLabel(new Rect(x,202,inside,32),
                    original.ToString(CultureInfo.InvariantCulture)+"   →   "+proposed.ToString(CultureInfo.InvariantCulture),comparison);
                float confirmW = Math.Min(166,inside*.60f);
                if (Button(new Rect(x+inside-confirmW-84,237,77,32),"cancel",T("取消","Cancel")))
                {
                    confirming=false; focused="preview";
                }
                if (Button(new Rect(x+inside-confirmW,237,confirmW,32),"confirm",
                    T("确认写入游戏","Confirm write to game"),true)) Confirm();
                return;
            }

            GUI.Label(new Rect(x,173,inside*.40f,22),T("新值","New value"),body);
            if (selected.Cap.HasValue)
                DrawFittedLabel(new Rect(x+inside*.40f,173,inside*.60f,22),
                    snapshot.Story == LiveGame.NeutralLens
                        ? T("范围 ","Range ")+selected.Minimum+" – "+selected.Cap.Value
                        : T("资源上限 ","Resource cap ")+selected.Cap.Value,rightCaption);
            Rect edit = new Rect(x,197,inside,33);
            if (Event.current.type==EventType.MouseDown && edit.Contains(Event.current.mousePosition)) focused="value";
            bool editing = focused == "value";
            PaperBox(edit,palette.Background,editing ? palette.Accent : palette.Border,6,editing ? 2 : 1);
            GUI.SetNextControlName("value");
            var settings = GUI.skin.settings;
            var oldCursor = settings.cursorColor;
            var oldSelection = settings.selectionColor;
            string entered;
            try
            {
                settings.cursorColor=palette.Text;
                settings.selectionColor=palette.TextSelection;
                entered=GUI.TextField(edit,draft,12,input);
            }
            finally { settings.cursorColor=oldCursor; settings.selectionColor=oldSelection; }
            if (entered != draft)
            {
                draft=entered;
                draftEdited=draft!=selected.Value.ToString(CultureInfo.InvariantCulture);
                stepBasis=null;
                Notice("","");
            }
            float buttonW = Math.Min(145,inside*.43f);
            float stepWidth = Math.Min(50,(inside-buttonW-10)/Steps.Length);
            var steps = new Rect(x,237,stepWidth*Steps.Length,32);
            Fill(steps,palette.Hover,16);
            for (int i=0;i<Steps.Length;i++)
            {
                var step = new Rect(x+i*stepWidth,237,stepWidth,32);
                if (i>0) Fill(new Rect(step.x,245,1,16),palette.Border);
                bool focusedStep = focused == StepLabels[i];
                if (focusedStep || step.Contains(Event.current.mousePosition))
                    PaperBox(step,palette.Surface,focusedStep ? palette.Text : palette.Border,15,focusedStep ? 2 : 1);
                if (Press(step,StepLabels[i],StepLabels[i],action))
                    Adjust(selected,Steps[i]);
            }
            if (Button(new Rect(x+inside-buttonW,237,buttonW,32),"preview",T("预览修改","Preview change"),true))
                Preview(selected);
        }

        [HideFromIl2Cpp]
        private void DrawFooter(float content)
        {
            var details = T(noticeZh,noticeEn);
            if (details != "")
            {
                bool signal = feedback != Feedback.Info;
                if (signal)
                    Fill(new Rect(Inset,286,content,39),feedback==Feedback.Success?palette.SuccessSurface:palette.WarningSurface,6);
                Color old = caption.normal.textColor;
                caption.normal.textColor = feedback==Feedback.Success ? palette.Success : feedback==Feedback.Warning ? palette.Warning : palette.Muted;
                GUI.Label(new Rect(Inset+(signal?9:0),286,content-(signal?18:0),39),details,caption);
                caption.normal.textColor = old;
            }
            Fill(new Rect(Inset,329,content,1),palette.Border);
            GUI.Label(new Rect(Inset,336,41,28),T("外观","Theme"),caption);
            float labelWidth = content >= 345 ? 57 : 43;
            float choiceWidth = (content-labelWidth-4)/ThemeControls.Length;
            palette.DrawGlass(new Rect(Inset+labelWidth,334,content-labelWidth,32),16,1,glass,rail:true);
            for (int i = 0; i < ThemeControls.Length; i++)
            {
                var choice = PanelAppearance.Choices[i];
                var rect = new Rect(Inset+labelWidth+2+i*choiceWidth,336,choiceWidth,28);
                bool selected = i == appearance, focus = focused == ThemeControls[i];
                bool hovered = rect.Contains(Event.current.mousePosition);
                if (selected || focus || hovered)
                    PaperBox(rect,palette.Surface,focus ? palette.Text : palette.Border,14,focus ? 2 : 1);
                if (selected)
                    Fill(new Rect(rect.x+rect.width/2-6,rect.y+rect.height-3,12,2),palette.Accent,1);
                if (choiceWidth >= 89) Fill(new Rect(rect.x+10,rect.y+11.5f,7,7),choice.Accent,3.5f);
                if (Press(rect,ThemeControls[i],T(choice.Chinese,choice.English),themeLabel) && !selected)
                {
                    appearance = i;
                    palette = choice;
                    if (!PanelPreferences.WriteAppearance(i))
                        Notice("外观已切换，本次选择未能保存。","Theme applied for this session only.","",Feedback.Warning);
                }
            }
            GUI.Label(new Rect(Inset,373,content-84,28),T("按 Ctrl 查看选项结果","Preview choices with Ctrl"),body);
            if (Button(new Rect(width-Inset-72,373,72,28),"choice-hints",
                    hintsEnabled ? T("已开启","On") : T("已关闭","Off"),primary:hintsEnabled))
            {
                hintsEnabled = !hintsEnabled;
                if (!PanelPreferences.WriteChoiceHints(hintsEnabled))
                    Notice("选项提示已切换，本次选择未能保存。","Choice previews changed for this session only.","",Feedback.Warning);
            }
            GUI.Label(new Rect(Inset,405,content,22),T("Ctrl+F8  显示或隐藏面板","Ctrl+F8  Show or hide panel"),rightCaption);
        }
    }
}
