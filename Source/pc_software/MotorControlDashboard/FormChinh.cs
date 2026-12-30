using System;
using System.Collections.Generic;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Text;
using System.Threading;
using System.Windows.Forms;
using System.Windows.Forms.DataVisualization.Charting;

namespace MotorControlDashboard
{
    /// <summary>Panel bat bo dem kep de giam nhap nhay khi cap nhat 50 Hz.</summary>
    internal class PanelChongNhay : Panel
    {
        /// <summary>Khoi tao panel voi DoubleBuffered.</summary>
        public PanelChongNhay()
        {
            DoubleBuffered = true;
            ResizeRedraw = true;
        }
    }

    /// <summary>TableLayoutPanel bat bo dem kep cho bo cuc co gian muot.</summary>
    internal class BangChongNhay : TableLayoutPanel
    {
        /// <summary>Khoi tao luoi bo cuc voi DoubleBuffered.</summary>
        public BangChongNhay()
        {
            DoubleBuffered = true;
            ResizeRedraw = true;
        }
    }

    /// <summary>Thanh bieu dien cong suat PWM hai chieu (-100% den +100%) co vach giua 0%.</summary>
    internal class ThanhMucPwm : Control
    {
        private double giaTri = 0.0;
        private Color mauThanh = Color.FromArgb(27, 73, 101);

        /// <summary>Khoi tao thanh muc PWM voi kich thuoc gon va bo dem kep.</summary>
        public ThanhMucPwm(Color mau)
        {
            mauThanh = mau;
            DoubleBuffered = true;
            ResizeRedraw = true;
            Height = 10;
            Width = 112;
        }

        /// <summary>Cap nhat gia tri PWM hien thi trong dai [-100, +100]%.</summary>
        public double GiaTri
        {
            get { return giaTri; }
            set
            {
                double moi = Math.Max(-100.0, Math.Min(100.0, value));
                if (Math.Abs(moi - giaTri) > 0.05)
                {
                    giaTri = moi;
                    Invalidate();
                }
            }
        }

        /// <summary>Ve nen xam, thanh muc theo chieu quay va vach moc 0% o chinh giua.</summary>
        protected override void OnPaint(PaintEventArgs e)
        {
            base.OnPaint(e);
            Graphics g = e.Graphics;
            int w = ClientSize.Width;
            int h = ClientSize.Height;
            if (w <= 2 || h <= 2) { return; }

            using (SolidBrush brNen = new SolidBrush(Color.FromArgb(229, 231, 235)))
            {
                g.FillRectangle(brNen, 0, 0, w, h);
            }

            int giua = w / 2;
            int doRong = (int)Math.Round((Math.Abs(giaTri) / 100.0) * (w / 2.0));
            if (doRong > 0)
            {
                using (SolidBrush br = new SolidBrush(mauThanh))
                {
                    if (giaTri >= 0.0)
                    {
                        g.FillRectangle(br, giua, 0, Math.Min(doRong, w - giua), h);
                    }
                    else
                    {
                        int trai = Math.Max(0, giua - doRong);
                        g.FillRectangle(br, trai, 0, giua - trai, h);
                    }
                }
            }

            using (Pen pGiua = new Pen(Color.FromArgb(100, 116, 139), 1))
            {
                g.DrawLine(pGiua, giua, 0, giua, h);
            }
        }
    }

    /// <summary>Cua so dieu khien hai dong co DC bo tri 2 cot gon thoang chuan cong nghiep.</summary>
    public class FormChinh : Form
    {
        private const int CHIA_MAU_DO_THI = 3;
        private const double BUOC_TRUC_X_GIAY = 0.3;
        private const double ALPHA_EMA = 0.35;
        private const int NODE_1 = 1;
        private const int NODE_2 = 2;
        private const int CHO_TIM_IP_MS = 2500;
        private const int SO_DONG_LOG_TOI_DA = 500;
        private const int SO_MAU_CSV_TOI_DA = 36000;

        /// <summary>Tap hop control cua mot khoi dieu khien dong co o cot trai.</summary>
        private class KhoiDongCoUI
        {
            public Label TrangThai;
            public Label RpmLon;
            public Label DongPhu;
            public Label PwmSo;
            public ThanhMucPwm PwmThanh;
            public TrackBar ThanhTruot;
            public NumericUpDown NhapRpm;
            public Button BtnChay;
            public Button BtnDung;
            public TextBox Kp;
            public TextBox Ki;
            public TextBox Kd;
            public Button BtnPid;
            public bool DangDongBo;
        }

        // Bang mau cong nghiep / hoc thuat tiet che, gon mat
        private readonly Color mauNen = Color.FromArgb(243, 244, 246);          // #F3F4F6
        private readonly Color mauToolbar = Color.FromArgb(249, 250, 251);      // #F9FAFB
        private readonly Color mauVien = Color.FromArgb(208, 215, 222);         // #D0D7DE
        private readonly Color mauVienNhe = Color.FromArgb(229, 231, 235);      // #E5E7EB
        private readonly Color mauNutNen = Color.FromArgb(248, 249, 250);       // #F8F9FA
        private readonly Color mauNutVien = Color.FromArgb(184, 192, 204);      // #B8C0CC
        private readonly Color mauNutHover = Color.FromArgb(233, 236, 239);     // #E9ECEF

        private readonly Color mauChu = Color.FromArgb(17, 24, 39);             // #111827
        private readonly Color mauChuPhu = Color.FromArgb(75, 85, 99);          // #4B5563
        private readonly Color mauChuMo = Color.FromArgb(107, 114, 128);        // #6B7280

        private readonly Color mauNavy = Color.FromArgb(27, 73, 101);           // #1B4965 (Slave 1)
        private readonly Color mauNavyHover = Color.FromArgb(21, 58, 81);
        private readonly Color mauDong = Color.FromArgb(154, 52, 18);           // #9A3412 (Slave 2)
        private readonly Color mauDat = Color.FromArgb(71, 85, 105);            // #475569 (Setpoint)
        private readonly Color mauXanhLa = Color.FromArgb(22, 101, 52);         // #166534 (Online / RUN)
        private readonly Color mauDoChu = Color.FromArgb(153, 27, 27);          // #991B1B (Offline / Error)
        private readonly Color mauEStop = Color.FromArgb(185, 28, 28);          // #B91C1C (E-Stop duy nhat)
        private readonly Color mauEStopHover = Color.FromArgb(153, 27, 27);

        private readonly Font fontThuong = new Font("Segoe UI", 9.0f, FontStyle.Regular);
        private readonly Font fontDam = new Font("Segoe UI", 9.0f, FontStyle.Bold);
        private readonly Font fontNho = new Font("Segoe UI", 8.25f, FontStyle.Regular);
        private readonly Font fontTieuDe = new Font("Segoe UI", 9.5f, FontStyle.Bold);
        private readonly Font fontMono = new Font("Consolas", 9.0f, FontStyle.Regular);
        private readonly Font fontMonoNho = new Font("Consolas", 8.5f, FontStyle.Regular);
        private readonly Font fontSoLon = new Font("Consolas", 23.0f, FontStyle.Bold);
        private readonly Font fontSoVua = new Font("Consolas", 12.0f, FontStyle.Bold);
        private readonly Font fontThanhGhi = new Font("Consolas", 13.0f, FontStyle.Bold);

        private readonly QuanLyKetNoiWiFi wifi = new QuanLyKetNoiWiFi();
        private readonly Queue<string> hangDoiLog = new Queue<string>();
        private readonly List<string> boDemCsv = new List<string>();
        private readonly object khoaCsv = new object();

        private double dat1 = 0.0;
        private double dat2 = 0.0;
        private double muot1 = 0.0;
        private double muot2 = 0.0;
        private double thoiGianCsv = 0.0;
        private int demGoi = 0;
        private int chiSoMau = 0;
        private int soDiemCuaSo = 40;
        private bool dangTim = false;
        private bool tamDungDoThi = false;
        private int cheDoLed = 2;

        // Thanh tren cung
        private TextBox txtIP;
        private TextBox txtPort;
        private Button btnTimIP;
        private Button btnKetNoi;
        private Label lblTrangThaiWifi;
        private Button btnStop;

        // Cot dieu khien ben trai
        private KhoiDongCoUI uiM1;
        private KhoiDongCoUI uiM2;
        private Button btnLedTat;
        private Button btnLedBat;
        private Button btnLedNhay;
        private Label lblLedPhanHoi;
        private Label lblNhietDo;
        private Label lblDoAm;

        // Khong gian tab ben phai
        private TabControl tabPhai;
        private Button btnTamDung;
        private Button btnXoaDoThi;
        private Button btnXuatCsv;
        private CheckBox chkLocEma;
        private ComboBox cboCuaSo;
        private Chart doThi1;
        private Chart doThi2;

        private Label lblRegState;
        private Label lblRegRx;
        private Label lblRegTxOk;
        private Label lblRegTxErr;
        private Label lblRegTec;
        private Label lblRegRec;
        private Label lblRegBerr;
        private Label lblRegLast;
        private Button btnPing;
        private CheckBox chkHienCanDiag;
        private Button btnLuuLog;
        private Button btnXoaLog;
        private TextBox txtLog;

        // Thanh trang thai day cua so
        private ToolStripStatusLabel tssWifi;
        private ToolStripStatusLabel tssCan;
        private ToolStripStatusLabel tssCsv;

        /// <summary>Khoi tao cua so chinh, dung bo cuc 2 cot gon thoang va gan su kien.</summary>
        public FormChinh()
        {
            DoubleBuffered = true;
            KeyPreview = true;
            DungGiaoDien();
            GanSuKien();
            CapNhatNutLED(cheDoLed);
        }

        /// <summary>Giai phong cac doi tuong Font do form khoi tao.</summary>
        protected override void Dispose(bool disposing)
        {
            if (disposing)
            {
                fontThuong.Dispose();
                fontDam.Dispose();
                fontNho.Dispose();
                fontTieuDe.Dispose();
                fontMono.Dispose();
                fontMonoNho.Dispose();
                fontSoLon.Dispose();
                fontSoVua.Dispose();
                fontThanhGhi.Dispose();
            }
            base.Dispose(disposing);
        }

        /// <summary>Dung bo cuc 2 cot: cot trai dieu khien truc tiep, cot phai gom 3 tab chuc nang.</summary>
        private void DungGiaoDien()
        {
            Text = "Điều khiển & Giám sát Động cơ DC qua CAN Bus — Đồ án 1";
            Size = new Size(1280, 780);
            MinimumSize = new Size(1100, 680);
            StartPosition = FormStartPosition.CenterScreen;
            Font = fontThuong;
            BackColor = mauNen;
            ForeColor = mauChu;

            SuspendLayout();

            BangChongNhay goc = new BangChongNhay
            {
                Dock = DockStyle.Fill,
                ColumnCount = 1,
                RowCount = 3,
                BackColor = mauNen,
                Margin = new Padding(0),
                Padding = new Padding(0)
            };
            goc.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
            goc.RowStyles.Add(new RowStyle(SizeType.Absolute, 48));   // Thanh tren
            goc.RowStyles.Add(new RowStyle(SizeType.Percent, 100));   // Than 2 cot
            goc.RowStyles.Add(new RowStyle(SizeType.Absolute, 24));   // StatusStrip

            BangChongNhay than = new BangChongNhay
            {
                Dock = DockStyle.Fill,
                ColumnCount = 2,
                RowCount = 1,
                BackColor = mauNen,
                Margin = new Padding(0),
                Padding = new Padding(0)
            };
            than.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 400)); // Cot dieu khien trai
            than.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));  // Khong gian tab phai
            than.RowStyles.Add(new RowStyle(SizeType.Percent, 100));

            than.Controls.Add(TaoCotTrai(), 0, 0);
            than.Controls.Add(TaoKhongGianTab(), 1, 0);

            goc.Controls.Add(TaoThanhTren(), 0, 0);
            goc.Controls.Add(than, 0, 1);
            goc.Controls.Add(TaoThanhTrangThai(), 0, 2);
            Controls.Add(goc);

            ResumeLayout(false);
            PerformLayout();
        }

        /// <summary>Tao thanh ket noi toi gian o tren cung va nut dung khan cap F12.</summary>
        private Panel TaoThanhTren()
        {
            Panel thanh = new PanelChongNhay { Dock = DockStyle.Fill, BackColor = mauToolbar };
            Panel vach = new Panel { Dock = DockStyle.Bottom, Height = 1, BackColor = mauVien };
            Panel ruot = new PanelChongNhay { Dock = DockStyle.Fill, BackColor = mauToolbar, Padding = new Padding(14, 0, 14, 0) };

            FlowLayoutPanel trai = new FlowLayoutPanel
            {
                Dock = DockStyle.Left,
                AutoSize = true,
                FlowDirection = FlowDirection.LeftToRight,
                WrapContents = false,
                Padding = new Padding(0, 10, 0, 0),
                BackColor = mauToolbar
            };

            Label lblIp = new Label { Text = "ESP32:", AutoSize = true, ForeColor = mauChuPhu, Margin = new Padding(0, 5, 6, 0) };
            txtIP = new TextBox
            {
                Text = "10.64.26.48",
                Width = 108,
                Font = fontMono,
                BorderStyle = BorderStyle.FixedSingle,
                Margin = new Padding(0, 2, 2, 0)
            };
            Label lblHaiCham = new Label { Text = ":", AutoSize = true, ForeColor = mauChuPhu, Font = fontDam, Margin = new Padding(1, 5, 2, 0) };
            txtPort = new TextBox
            {
                Text = "5000",
                Width = 50,
                Font = fontMono,
                TextAlign = HorizontalAlignment.Center,
                BorderStyle = BorderStyle.FixedSingle,
                Margin = new Padding(0, 2, 10, 0)
            };

            btnTimIP = TaoNutTrungTinh("Tìm IP", 84, 27);
            btnTimIP.Margin = new Padding(0, 0, 6, 0);

            btnKetNoi = TaoNutChinh("Kết nối", 92, 27);
            btnKetNoi.Margin = new Padding(0, 0, 14, 0);

            lblTrangThaiWifi = new Label
            {
                Text = "○ Chưa kết nối",
                AutoSize = true,
                Font = fontDam,
                ForeColor = mauChuPhu,
                Margin = new Padding(0, 5, 0, 0)
            };

            trai.Controls.AddRange(new Control[]
            {
                lblIp, txtIP, lblHaiCham, txtPort, btnTimIP, btnKetNoi, lblTrangThaiWifi
            });

            Panel phai = new Panel { Dock = DockStyle.Right, Width = 186, BackColor = mauToolbar, Padding = new Padding(0, 8, 0, 8) };
            btnStop = new Button
            {
                Text = "DỪNG KHẨN CẤP (F12)",
                Dock = DockStyle.Fill,
                BackColor = mauEStop,
                ForeColor = Color.White,
                FlatStyle = FlatStyle.Flat,
                Font = fontDam,
                Cursor = Cursors.Hand
            };
            btnStop.FlatAppearance.BorderSize = 1;
            btnStop.FlatAppearance.BorderColor = mauEStopHover;
            btnStop.FlatAppearance.MouseOverBackColor = mauEStopHover;
            phai.Controls.Add(btnStop);

            ruot.Controls.Add(phai);
            ruot.Controls.Add(trai);
            thanh.Controls.Add(ruot);
            thanh.Controls.Add(vach);
            return thanh;
        }

        /// <summary>Tao cot dieu khien ben trai gom hai khoi dong co thoang, de doc tu xa.</summary>
        private Panel TaoCotTrai()
        {
            Panel cot = new PanelChongNhay { Dock = DockStyle.Fill, BackColor = Color.White };
            Panel vachPhai = new Panel { Dock = DockStyle.Right, Width = 1, BackColor = mauVien };

            BangChongNhay chia = new BangChongNhay
            {
                Dock = DockStyle.Fill,
                ColumnCount = 1,
                RowCount = 3,
                BackColor = Color.White,
                Margin = new Padding(0),
                Padding = new Padding(0)
            };
            chia.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
            chia.RowStyles.Add(new RowStyle(SizeType.Percent, 50));
            chia.RowStyles.Add(new RowStyle(SizeType.Absolute, 1));
            chia.RowStyles.Add(new RowStyle(SizeType.Percent, 50));

            Panel m1 = TaoKhoiDongCo("ĐỘNG CƠ 1  (Slave 1)", mauNavy, NODE_1, TaoHangLED(), out uiM1);
            Panel ngan = new Panel { Dock = DockStyle.Fill, BackColor = mauVien, Margin = new Padding(0) };
            Panel m2 = TaoKhoiDongCo("ĐỘNG CƠ 2  (Slave 2)", mauDong, NODE_2, TaoHangDHT(), out uiM2);

            chia.Controls.Add(m1, 0, 0);
            chia.Controls.Add(ngan, 0, 1);
            chia.Controls.Add(m2, 0, 2);

            cot.Controls.Add(chia);
            cot.Controls.Add(vachPhai);
            return cot;
        }

        /// <summary>Tao mot khoi dieu khien dong co sach se, khong long nhieu hop vien con.</summary>
        private Panel TaoKhoiDongCo(string tieuDe, Color mauNhan, int node, Control hangNgoaiVi, out KhoiDongCoUI ui)
        {
            KhoiDongCoUI k = new KhoiDongCoUI();
            ui = k;

            Panel khung = new PanelChongNhay
            {
                Dock = DockStyle.Fill,
                BackColor = Color.White,
                Padding = new Padding(20, 16, 20, 14)
            };

            BangChongNhay luoi = new BangChongNhay
            {
                Dock = DockStyle.Fill,
                ColumnCount = 1,
                RowCount = 6,
                BackColor = Color.White
            };
            luoi.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
            luoi.RowStyles.Add(new RowStyle(SizeType.Absolute, 26));  // Tieu de + trang thai
            luoi.RowStyles.Add(new RowStyle(SizeType.Absolute, 76));  // So RPM lon + thanh PWM
            luoi.RowStyles.Add(new RowStyle(SizeType.Absolute, 54));  // Thanh truot toc do
            luoi.RowStyles.Add(new RowStyle(SizeType.Absolute, 42));  // Hang nhap RPM + Chay/Dung
            luoi.RowStyles.Add(new RowStyle(SizeType.Percent, 100));  // Hang chinh PID truc tiep
            luoi.RowStyles.Add(new RowStyle(SizeType.Absolute, 44));  // Hang ngoai vi rieng

            // 1. Tieu de + Trang thai
            Panel dau = new Panel { Dock = DockStyle.Fill, BackColor = Color.White };
            Label lblTen = new Label
            {
                Text = tieuDe,
                Font = fontTieuDe,
                ForeColor = mauChu,
                Dock = DockStyle.Left,
                AutoSize = true,
                Padding = new Padding(0, 3, 0, 0)
            };
            k.TrangThai = new Label
            {
                Text = "○ Mất kết nối",
                Font = fontDam,
                ForeColor = mauDoChu,
                Dock = DockStyle.Right,
                Width = 112,
                TextAlign = ContentAlignment.MiddleRight
            };
            dau.Controls.Add(lblTen);
            dau.Controls.Add(k.TrangThai);

            // 2. Hero RPM readout (trai) + PWM effort bar (phai)
            Panel chiSo = new Panel { Dock = DockStyle.Fill, BackColor = Color.White, Padding = new Padding(0, 6, 0, 4) };
            Panel phaiPwm = new Panel { Dock = DockStyle.Right, Width = 116, BackColor = Color.White, Padding = new Padding(0, 6, 0, 0) };
            Label lblPwmNhan = new Label { Text = "Công suất PWM", Font = fontNho, ForeColor = mauChuMo, Dock = DockStyle.Top, Height = 16, TextAlign = ContentAlignment.TopRight };
            k.PwmSo = new Label { Text = "0.0 %", Font = fontSoVua, ForeColor = mauChu, Dock = DockStyle.Top, Height = 24, TextAlign = ContentAlignment.MiddleRight };
            k.PwmThanh = new ThanhMucPwm(mauNhan) { Dock = DockStyle.Top, Margin = new Padding(0, 4, 0, 0) };
            Panel demPwm = new Panel { Dock = DockStyle.Top, Height = 5, BackColor = Color.White };
            phaiPwm.Controls.Add(k.PwmThanh);
            phaiPwm.Controls.Add(demPwm);
            phaiPwm.Controls.Add(k.PwmSo);
            phaiPwm.Controls.Add(lblPwmNhan);

            Panel traiRpm = new Panel { Dock = DockStyle.Fill, BackColor = Color.White };
            FlowLayoutPanel hangSo = new FlowLayoutPanel
            {
                Dock = DockStyle.Top,
                Height = 40,
                FlowDirection = FlowDirection.LeftToRight,
                WrapContents = false,
                Margin = new Padding(0),
                Padding = new Padding(0)
            };
            k.RpmLon = new Label { Text = "0.0", Font = fontSoLon, ForeColor = mauNhan, AutoSize = true, Margin = new Padding(0, 0, 4, 0) };
            Label lblDonVi = new Label { Text = "RPM", Font = fontDam, ForeColor = mauChuPhu, AutoSize = true, Margin = new Padding(0, 16, 0, 0) };
            hangSo.Controls.AddRange(new Control[] { k.RpmLon, lblDonVi });

            k.DongPhu = new Label
            {
                Text = "Đặt: 0.0  •  Sai số: 0.0 RPM",
                Font = fontNho,
                ForeColor = mauChuPhu,
                Dock = DockStyle.Top,
                Height = 20,
                Padding = new Padding(2, 2, 0, 0)
            };
            traiRpm.Controls.Add(k.DongPhu);
            traiRpm.Controls.Add(hangSo);

            chiSo.Controls.Add(traiRpm);
            chiSo.Controls.Add(phaiPwm);

            // 3. Thanh truot toc do truc quan (-120..+120 RPM)
            Panel vungTruot = new Panel { Dock = DockStyle.Fill, BackColor = Color.White, Padding = new Padding(0, 4, 0, 0) };
            k.ThanhTruot = new TrackBar
            {
                Minimum = -120,
                Maximum = 120,
                Value = 60,
                TickFrequency = 30,
                SmallChange = 5,
                LargeChange = 15,
                AutoSize = false,
                Height = 32,
                Dock = DockStyle.Top,
                BackColor = Color.White
            };
            Panel nhanMoc = new Panel { Dock = DockStyle.Top, Height = 18, BackColor = Color.White };
            Label mTrai = new Label { Text = "-120", Font = fontMonoNho, ForeColor = mauChuMo, Dock = DockStyle.Left, Width = 44 };
            Label mGiua = new Label { Text = "0", Font = fontMonoNho, ForeColor = mauChuMo, Dock = DockStyle.Fill, TextAlign = ContentAlignment.TopCenter };
            Label mPhai = new Label { Text = "+120", Font = fontMonoNho, ForeColor = mauChuMo, Dock = DockStyle.Right, Width = 44, TextAlign = ContentAlignment.TopRight };
            nhanMoc.Controls.Add(mGiua);
            nhanMoc.Controls.Add(mTrai);
            nhanMoc.Controls.Add(mPhai);

            vungTruot.Controls.Add(nhanMoc);
            vungTruot.Controls.Add(k.ThanhTruot);

            // 4. Hang nhap gia tri chinh xac + nut Chay / Dung
            FlowLayoutPanel hangNut = new FlowLayoutPanel
            {
                Dock = DockStyle.Fill,
                FlowDirection = FlowDirection.LeftToRight,
                WrapContents = false,
                Padding = new Padding(0, 6, 0, 0),
                BackColor = Color.White
            };
            Label lblToc = new Label { Text = "Tốc độ (RPM):", AutoSize = true, ForeColor = mauChuPhu, Margin = new Padding(0, 5, 6, 0) };
            k.NhapRpm = new NumericUpDown
            {
                Minimum = -130,
                Maximum = 130,
                Increment = 5,
                DecimalPlaces = 1,
                Value = 60,
                Width = 74,
                Font = fontMono,
                TextAlign = HorizontalAlignment.Right,
                Margin = new Padding(0, 2, 10, 0)
            };
            k.BtnChay = TaoNutChinh("Chạy", 76, 28);
            k.BtnChay.Margin = new Padding(0, 0, 6, 0);
            k.BtnDung = TaoNutTrungTinh("Dừng", 70, 28);
            k.BtnDung.Margin = new Padding(0, 0, 0, 0);
            hangNut.Controls.AddRange(new Control[] { lblToc, k.NhapRpm, k.BtnChay, k.BtnDung });

            // Dong bo hai chieu thanh truot <-> NumericUpDown (chi gui khi bam Chay / Enter de an toan)
            k.ThanhTruot.Scroll += delegate
            {
                if (k.DangDongBo) { return; }
                k.DangDongBo = true;
                k.NhapRpm.Value = k.ThanhTruot.Value;
                k.DangDongBo = false;
            };
            k.NhapRpm.ValueChanged += delegate
            {
                if (k.DangDongBo) { return; }
                k.DangDongBo = true;
                int v = (int)Math.Round(k.NhapRpm.Value);
                k.ThanhTruot.Value = Math.Max(k.ThanhTruot.Minimum, Math.Min(k.ThanhTruot.Maximum, v));
                k.DangDongBo = false;
            };
            k.NhapRpm.KeyDown += delegate (object sender, KeyEventArgs e)
            {
                if (e.KeyCode == Keys.Enter)
                {
                    e.SuppressKeyPress = true;
                    ChayDongCo(node, (double)k.NhapRpm.Value);
                }
            };

            // 5. Hang cap nhat he so PID truc tiep ngay tren man hinh chinh
            FlowLayoutPanel hangPid = new FlowLayoutPanel
            {
                Dock = DockStyle.Fill,
                FlowDirection = FlowDirection.LeftToRight,
                WrapContents = false,
                Padding = new Padding(0, 10, 0, 0),
                Margin = new Padding(0),
                BackColor = Color.White
            };
            k.Kp = TaoONhapPid("1.00", 54);
            k.Ki = TaoONhapPid("3.50", 54);
            k.Kd = TaoONhapPid("0.020", 58);
            k.BtnPid = TaoNutTrungTinh("Gửi PID", 74, 25);
            k.BtnPid.Font = fontDam;
            k.BtnPid.Padding = new Padding(0);
            k.BtnPid.Margin = new Padding(8, 0, 0, 0);

            KeyEventHandler xuLyEnterPid = delegate (object sender, KeyEventArgs e)
            {
                if (e.KeyCode == Keys.Enter)
                {
                    e.SuppressKeyPress = true;
                    CapNhatPID(node, k);
                }
            };
            k.Kp.KeyDown += xuLyEnterPid;
            k.Ki.KeyDown += xuLyEnterPid;
            k.Kd.KeyDown += xuLyEnterPid;

            hangPid.Controls.AddRange(new Control[]
            {
                new Label { Text = "Kp", AutoSize = true, ForeColor = mauChuPhu, Margin = new Padding(0, 5, 3, 0) },
                k.Kp,
                new Label { Text = "Ki", AutoSize = true, ForeColor = mauChuPhu, Margin = new Padding(6, 5, 3, 0) },
                k.Ki,
                new Label { Text = "Kd", AutoSize = true, ForeColor = mauChuPhu, Margin = new Padding(6, 5, 3, 0) },
                k.Kd,
                k.BtnPid
            });

            // 6. Hang ngoai vi rieng co vach ngan mong
            Panel vungNgoaiVi = new Panel { Dock = DockStyle.Fill, BackColor = Color.White, Padding = new Padding(0, 10, 0, 0) };
            Panel vachNgoaiVi = new Panel { Dock = DockStyle.Top, Height = 1, BackColor = mauVienNhe };
            hangNgoaiVi.Dock = DockStyle.Fill;
            vungNgoaiVi.Controls.Add(hangNgoaiVi);
            vungNgoaiVi.Controls.Add(vachNgoaiVi);

            luoi.Controls.Add(dau, 0, 0);
            luoi.Controls.Add(chiSo, 0, 1);
            luoi.Controls.Add(vungTruot, 0, 2);
            luoi.Controls.Add(hangNut, 0, 3);
            luoi.Controls.Add(hangPid, 0, 4);
            luoi.Controls.Add(vungNgoaiVi, 0, 5);

            khung.Controls.Add(luoi);
            return khung;
        }

        /// <summary>Tao hang 3 nut che do LED PB12 va phan hoi trang thai cho Slave 1.</summary>
        private Control TaoHangLED()
        {
            Panel hang = new Panel { Dock = DockStyle.Fill, BackColor = Color.White, Padding = new Padding(0, 5, 0, 0) };

            FlowLayoutPanel trai = new FlowLayoutPanel
            {
                Dock = DockStyle.Left,
                AutoSize = true,
                FlowDirection = FlowDirection.LeftToRight,
                WrapContents = false,
                Margin = new Padding(0),
                Padding = new Padding(0)
            };
            Label nhan = new Label { Text = "LED PB12:", AutoSize = true, ForeColor = mauChuPhu, Margin = new Padding(0, 5, 8, 0) };
            btnLedTat = TaoNutTrungTinh("Tắt", 48, 26);
            btnLedTat.Padding = new Padding(0);
            btnLedTat.Margin = new Padding(0, 0, 4, 0);
            btnLedBat = TaoNutTrungTinh("Sáng", 52, 26);
            btnLedBat.Padding = new Padding(0);
            btnLedBat.Margin = new Padding(0, 0, 4, 0);
            btnLedNhay = TaoNutTrungTinh("Nháy", 54, 26);
            btnLedNhay.Padding = new Padding(0);
            btnLedNhay.Margin = new Padding(0, 0, 0, 0);
            trai.Controls.AddRange(new Control[] { nhan, btnLedTat, btnLedBat, btnLedNhay });

            lblLedPhanHoi = new Label
            {
                Text = "Đang tắt",
                Font = fontNho,
                ForeColor = mauChuPhu,
                Dock = DockStyle.Right,
                Width = 96,
                TextAlign = ContentAlignment.MiddleRight
            };

            hang.Controls.Add(lblLedPhanHoi);
            hang.Controls.Add(trai);
            return hang;
        }

        /// <summary>Tao hang doc nhiet do va do am cam bien DHT11 gon gang tren mot dong.</summary>
        private Control TaoHangDHT()
        {
            Panel hang = new Panel { Dock = DockStyle.Fill, BackColor = Color.White, Padding = new Padding(0, 5, 0, 0) };
            Label nhan = new Label
            {
                Text = "Cảm biến DHT11 (PB12)",
                Font = fontThuong,
                ForeColor = mauChuPhu,
                Dock = DockStyle.Left,
                AutoSize = true,
                Padding = new Padding(0, 4, 0, 0)
            };
            FlowLayoutPanel phai = new FlowLayoutPanel
            {
                Dock = DockStyle.Right,
                AutoSize = true,
                FlowDirection = FlowDirection.LeftToRight,
                WrapContents = false,
                Padding = new Padding(0, 1, 0, 0)
            };
            lblNhietDo = new Label { Text = "-- °C", Font = fontSoVua, ForeColor = mauNavy, AutoSize = true, Margin = new Padding(0, 0, 10, 0) };
            Label cham = new Label { Text = "•", Font = fontDam, ForeColor = mauChuMo, AutoSize = true, Margin = new Padding(0, 3, 10, 0) };
            lblDoAm = new Label { Text = "-- %", Font = fontSoVua, ForeColor = mauNavy, AutoSize = true, Margin = new Padding(0, 0, 0, 0) };
            phai.Controls.AddRange(new Control[] { lblNhietDo, cham, lblDoAm });

            hang.Controls.Add(phai);
            hang.Controls.Add(nhan);
            return hang;
        }

        /// <summary>Tao vung lam viec ben phai gom 2 tab gon ro: Bieu do PID va Chan doan CAN.</summary>
        private Control TaoKhongGianTab()
        {
            Panel nen = new PanelChongNhay { Dock = DockStyle.Fill, BackColor = mauNen, Padding = new Padding(12, 10, 12, 10) };

            tabPhai = new TabControl
            {
                Dock = DockStyle.Fill,
                Font = fontThuong,
                Padding = new Point(14, 6)
            };

            TabPage tabBieuDo = new TabPage("Biểu đồ đáp ứng PID") { BackColor = Color.White, Padding = new Padding(0) };
            tabBieuDo.Controls.Add(TaoTabBieuDo());

            TabPage tabChanDoan = new TabPage("Chẩn đoán CAN & Nhật ký") { BackColor = Color.White, Padding = new Padding(0) };
            tabChanDoan.Controls.Add(TaoTabChanDoan());

            tabPhai.TabPages.Add(tabBieuDo);
            tabPhai.TabPages.Add(tabChanDoan);

            nen.Controls.Add(tabPhai);
            return nen;
        }

        /// <summary>Tab 1: Hai bieu do lon xep doc thoang mat kem thanh cong cu gon.</summary>
        private Control TaoTabBieuDo()
        {
            Panel khung = new PanelChongNhay { Dock = DockStyle.Fill, BackColor = Color.White };

            Panel thanh = new Panel { Dock = DockStyle.Top, Height = 40, BackColor = mauToolbar, Padding = new Padding(12, 0, 12, 0) };
            Panel vach = new Panel { Dock = DockStyle.Bottom, Height = 1, BackColor = mauVienNhe };

            FlowLayoutPanel trai = new FlowLayoutPanel
            {
                Dock = DockStyle.Left,
                AutoSize = true,
                FlowDirection = FlowDirection.LeftToRight,
                WrapContents = false,
                Padding = new Padding(0, 7, 0, 0)
            };
            btnTamDung = TaoNutTrungTinh("Tạm dừng", 82, 26);
            btnTamDung.Margin = new Padding(0, 0, 6, 0);
            btnXoaDoThi = TaoNutTrungTinh("Xóa đồ thị", 82, 26);
            btnXoaDoThi.Margin = new Padding(0, 0, 6, 0);
            btnXuatCsv = TaoNutTrungTinh("Xuất CSV", 80, 26);
            btnXuatCsv.Margin = new Padding(0, 0, 0, 0);
            trai.Controls.AddRange(new Control[] { btnTamDung, btnXoaDoThi, btnXuatCsv });

            FlowLayoutPanel phai = new FlowLayoutPanel
            {
                Dock = DockStyle.Right,
                AutoSize = true,
                FlowDirection = FlowDirection.LeftToRight,
                WrapContents = false,
                Padding = new Padding(0, 8, 0, 0)
            };
            chkLocEma = new CheckBox
            {
                Text = "Lọc EMA (0.35)",
                Checked = true,
                AutoSize = true,
                ForeColor = mauChu,
                Margin = new Padding(0, 3, 14, 0)
            };
            Label lblCuaSo = new Label { Text = "Cửa sổ:", AutoSize = true, ForeColor = mauChuPhu, Margin = new Padding(0, 4, 4, 0) };
            cboCuaSo = new ComboBox
            {
                DropDownStyle = ComboBoxStyle.DropDownList,
                Width = 90,
                Font = fontNho,
                Margin = new Padding(0, 1, 0, 0)
            };
            cboCuaSo.Items.AddRange(new object[] { "40 mẫu", "100 mẫu", "200 mẫu" });
            cboCuaSo.SelectedIndex = 0;
            phai.Controls.AddRange(new Control[] { chkLocEma, lblCuaSo, cboCuaSo });

            thanh.Controls.Add(trai);
            thanh.Controls.Add(phai);
            thanh.Controls.Add(vach);

            BangChongNhay luoi = new BangChongNhay
            {
                Dock = DockStyle.Fill,
                ColumnCount = 1,
                RowCount = 2,
                BackColor = Color.White,
                Padding = new Padding(10, 8, 10, 8)
            };
            luoi.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
            luoi.RowStyles.Add(new RowStyle(SizeType.Percent, 50));
            luoi.RowStyles.Add(new RowStyle(SizeType.Percent, 50));

            doThi1 = TaoDoThi("Động cơ 1 — Slave 1", mauNavy);
            doThi2 = TaoDoThi("Động cơ 2 — Slave 2", mauDong);

            Panel p1 = new Panel { Dock = DockStyle.Fill, BackColor = mauVienNhe, Padding = new Padding(1), Margin = new Padding(0, 0, 0, 5) };
            doThi1.Dock = DockStyle.Fill;
            p1.Controls.Add(doThi1);

            Panel p2 = new Panel { Dock = DockStyle.Fill, BackColor = mauVienNhe, Padding = new Padding(1), Margin = new Padding(0, 5, 0, 0) };
            doThi2.Dock = DockStyle.Fill;
            p2.Controls.Add(doThi2);

            luoi.Controls.Add(p1, 0, 0);
            luoi.Controls.Add(p2, 0, 1);

            khung.Controls.Add(luoi);
            khung.Controls.Add(thanh);
            return khung;
        }

        /// <summary>Khoi tao mot bieu do dap ung van toc sach, trung thuc bang duong Line.</summary>
        private Chart TaoDoThi(string tieuDe, Color mauDuongThuc)
        {
            Chart bd = new Chart
            {
                Size = new Size(800, 260),
                MinimumSize = new Size(160, 120),
                BackColor = Color.White,
                AntiAliasing = AntiAliasingStyles.All,
                TextAntiAliasingQuality = TextAntiAliasingQuality.High
            };

            ChartArea vung = new ChartArea("Chinh")
            {
                BackColor = Color.White,
                BorderColor = Color.FromArgb(203, 213, 225),
                BorderDashStyle = ChartDashStyle.Solid,
                BorderWidth = 1
            };

            vung.AxisX.Enabled = AxisEnabled.True;
            vung.AxisX.Title = "Thời gian (s)";
            vung.AxisX.TitleFont = fontNho;
            vung.AxisX.LabelStyle.Font = fontNho;
            vung.AxisX.LabelStyle.Format = "0.0";
            vung.AxisX.LineColor = Color.FromArgb(100, 116, 139);
            vung.AxisX.MajorGrid.LineColor = Color.FromArgb(229, 231, 235);
            vung.AxisX.MajorTickMark.LineColor = Color.FromArgb(100, 116, 139);
            vung.AxisX.Minimum = 0.0;
            vung.AxisX.Maximum = soDiemCuaSo * BUOC_TRUC_X_GIAY;

            vung.AxisY.Enabled = AxisEnabled.True;
            vung.AxisY.Title = "Vận tốc (RPM)";
            vung.AxisY.TitleFont = fontNho;
            vung.AxisY.LabelStyle.Font = fontNho;
            vung.AxisY.LineColor = Color.FromArgb(100, 116, 139);
            vung.AxisY.MajorGrid.LineColor = Color.FromArgb(229, 231, 235);
            vung.AxisY.MajorTickMark.LineColor = Color.FromArgb(100, 116, 139);
            vung.AxisY.Minimum = -140;
            vung.AxisY.Maximum = 140;
            vung.AxisY.Interval = 40;
            vung.AxisY.MinorGrid.Enabled = false;
            vung.AxisY.StripLines.Add(new StripLine
            {
                IntervalOffset = 0,
                StripWidth = 0,
                BorderColor = Color.FromArgb(148, 163, 184),
                BorderWidth = 1
            });

            bd.ChartAreas.Add(vung);
            bd.Legends.Add(new Legend("ChuGiai")
            {
                Docking = Docking.Top,
                Alignment = StringAlignment.Far,
                BackColor = Color.Transparent,
                Font = fontNho,
                IsDockedInsideChartArea = false
            });
            bd.Titles.Add(new Title(tieuDe)
            {
                Docking = Docking.Top,
                Alignment = ContentAlignment.MiddleLeft,
                Font = fontDam,
                ForeColor = mauChu
            });

            bd.Series.Add(new Series("Tốc độ đặt")
            {
                ChartType = SeriesChartType.StepLine,
                Color = mauDat,
                BorderWidth = 2,
                BorderDashStyle = ChartDashStyle.Dash
            });
            bd.Series.Add(new Series("Tốc độ thực tế")
            {
                ChartType = SeriesChartType.Line,
                Color = mauDuongThuc,
                BorderWidth = 2
            });
            return bd;
        }

        /// <summary>Tao o nhap so PID dung font Consolas, can giua cho hang chinh PID truc tiep.</summary>
        private TextBox TaoONhapPid(string macDinh, int rong)
        {
            return new TextBox
            {
                Text = macDinh,
                Width = rong,
                Font = fontMono,
                TextAlign = HorizontalAlignment.Center,
                BorderStyle = BorderStyle.FixedSingle,
                Margin = new Padding(0, 2, 2, 0)
            };
        }

        /// <summary>Tab 3: Bang 8 thanh ghi chan doan CAN va nhat ky giao tiep day du.</summary>
        private Control TaoTabChanDoan()
        {
            Panel khung = new PanelChongNhay { Dock = DockStyle.Fill, BackColor = Color.White, Padding = new Padding(14, 12, 14, 12) };

            // Hang thanh ghi CANDIAG 8 o
            Panel dauCan = new Panel { Dock = DockStyle.Top, Height = 30, BackColor = Color.White };
            Label lblTieuDe = new Label { Text = "Trạng thái phần cứng CAN (TWAI — cập nhật 1 Hz)", Font = fontDam, ForeColor = mauChu, Dock = DockStyle.Left, AutoSize = true, Padding = new Padding(0, 5, 0, 0) };
            btnPing = TaoNutTrungTinh("Gửi Ping CAN", 104, 26);
            btnPing.Dock = DockStyle.Right;
            dauCan.Controls.Add(lblTieuDe);
            dauCan.Controls.Add(btnPing);

            BangChongNhay luoiReg = new BangChongNhay
            {
                Dock = DockStyle.Top,
                Height = 68,
                ColumnCount = 8,
                RowCount = 1,
                Padding = new Padding(0, 6, 0, 10),
                BackColor = Color.White
            };
            for (int i = 0; i < 8; i++)
            {
                luoiReg.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 12.5f));
            }
            luoiReg.RowStyles.Add(new RowStyle(SizeType.Percent, 100));

            luoiReg.Controls.Add(TaoOThanhGhi("Trạng thái", "--", out lblRegState), 0, 0);
            luoiReg.Controls.Add(TaoOThanhGhi("RX (gói)", "0", out lblRegRx), 1, 0);
            luoiReg.Controls.Add(TaoOThanhGhi("TX thành công", "0", out lblRegTxOk), 2, 0);
            luoiReg.Controls.Add(TaoOThanhGhi("TX lỗi", "0", out lblRegTxErr), 3, 0);
            luoiReg.Controls.Add(TaoOThanhGhi("TEC", "0", out lblRegTec), 4, 0);
            luoiReg.Controls.Add(TaoOThanhGhi("REC", "0", out lblRegRec), 5, 0);
            luoiReg.Controls.Add(TaoOThanhGhi("Lỗi bit (BERR)", "0", out lblRegBerr), 6, 0);
            luoiReg.Controls.Add(TaoOThanhGhi("Khung cuối", "--", out lblRegLast), 7, 0);

            // Vung nhat ky full-height
            Panel hopLog = new PanelChongNhay { Dock = DockStyle.Fill, BackColor = mauVien, Padding = new Padding(1) };
            Panel ruotLog = new PanelChongNhay { Dock = DockStyle.Fill, BackColor = Color.White };

            Panel dauLog = new Panel { Dock = DockStyle.Top, Height = 36, BackColor = mauToolbar, Padding = new Padding(10, 0, 8, 0) };
            Panel vachLog = new Panel { Dock = DockStyle.Bottom, Height = 1, BackColor = mauVienNhe };
            Label lblLog = new Label { Text = "Nhật ký lệnh && kết nối (tối đa 500 dòng)", Font = fontDam, ForeColor = mauChu, Dock = DockStyle.Left, AutoSize = true, Padding = new Padding(0, 9, 0, 0) };

            FlowLayoutPanel phaiLog = new FlowLayoutPanel
            {
                Dock = DockStyle.Right,
                AutoSize = true,
                FlowDirection = FlowDirection.LeftToRight,
                WrapContents = false,
                Padding = new Padding(0, 4, 0, 0)
            };
            chkHienCanDiag = new CheckBox
            {
                Text = "Hiện dòng CANDIAG",
                Checked = false,
                AutoSize = true,
                ForeColor = mauChu,
                Margin = new Padding(0, 5, 12, 0)
            };
            btnLuuLog = TaoNutTrungTinh("Lưu log", 74, 27);
            btnLuuLog.Padding = new Padding(0);
            btnLuuLog.Margin = new Padding(0, 0, 6, 0);
            btnXoaLog = TaoNutTrungTinh("Xóa", 54, 27);
            btnXoaLog.Padding = new Padding(0);
            phaiLog.Controls.AddRange(new Control[] { chkHienCanDiag, btnLuuLog, btnXoaLog });

            dauLog.Controls.Add(lblLog);
            dauLog.Controls.Add(phaiLog);
            dauLog.Controls.Add(vachLog);

            txtLog = new TextBox
            {
                Multiline = true,
                ReadOnly = true,
                BorderStyle = BorderStyle.None,
                BackColor = Color.White,
                ForeColor = mauChu,
                ScrollBars = ScrollBars.Vertical,
                Font = fontMono,
                Dock = DockStyle.Fill
            };

            ruotLog.Controls.Add(txtLog);
            ruotLog.Controls.Add(dauLog);
            hopLog.Controls.Add(ruotLog);

            khung.Controls.Add(hopLog);
            khung.Controls.Add(luoiReg);
            khung.Controls.Add(dauCan);
            return khung;
        }

        /// <summary>Tao mot o hien thi thanh ghi chan doan CAN kieu cong nghiep.</summary>
        private Panel TaoOThanhGhi(string nhan, string macDinh, out Label lblGiaTri)
        {
            Panel vien = new Panel { Dock = DockStyle.Fill, BackColor = mauVienNhe, Padding = new Padding(1), Margin = new Padding(0, 0, 4, 0) };
            Panel nen = new Panel { Dock = DockStyle.Fill, BackColor = mauToolbar };
            Label lNho = new Label { Text = nhan, Font = fontNho, ForeColor = mauChuPhu, Dock = DockStyle.Top, Height = 18, TextAlign = ContentAlignment.BottomCenter };
            lblGiaTri = new Label { Text = macDinh, Font = fontThanhGhi, ForeColor = mauChu, Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleCenter };
            nen.Controls.Add(lblGiaTri);
            nen.Controls.Add(lNho);
            vien.Controls.Add(nen);
            return vien;
        }

        /// <summary>Tao thanh trang thai toi gian 3 muc o day cua so.</summary>
        private StatusStrip TaoThanhTrangThai()
        {
            StatusStrip bar = new StatusStrip
            {
                SizingGrip = false,
                BackColor = Color.FromArgb(229, 231, 235),
                Dock = DockStyle.Fill,
                Padding = new Padding(10, 0, 12, 0)
            };

            tssWifi = new ToolStripStatusLabel
            {
                Text = "Wi-Fi: Chưa kết nối",
                Font = fontNho,
                ForeColor = mauChu,
                BorderSides = ToolStripStatusLabelBorderSides.Right,
                BorderStyle = Border3DStyle.Etched,
                Margin = new Padding(0, 2, 8, 2)
            };
            tssCan = new ToolStripStatusLabel
            {
                Text = "CAN Bus: Đang chờ",
                Font = fontNho,
                ForeColor = mauChuPhu,
                Margin = new Padding(0, 2, 8, 2)
            };
            tssCsv = new ToolStripStatusLabel
            {
                Text = "CSV: 0 mẫu",
                Font = fontNho,
                ForeColor = mauChuPhu,
                Spring = true,
                TextAlign = ContentAlignment.MiddleRight
            };

            bar.Items.AddRange(new ToolStripItem[] { tssWifi, tssCan, tssCsv });
            return bar;
        }

        /// <summary>Tao nut bam trung tinh vien mong kieu cong nghiep.</summary>
        private Button TaoNutTrungTinh(string chu, int rong, int cao)
        {
            Button nut = new Button
            {
                Text = chu,
                Size = new Size(rong, cao),
                BackColor = mauNutNen,
                ForeColor = mauChu,
                Font = fontThuong,
                FlatStyle = FlatStyle.Flat,
                Cursor = Cursors.Hand
            };
            nut.FlatAppearance.BorderSize = 1;
            nut.FlatAppearance.BorderColor = mauNutVien;
            nut.FlatAppearance.MouseOverBackColor = mauNutHover;
            return nut;
        }

        /// <summary>Tao nut bam hanh dong chinh mau xanh navy ky thuat.</summary>
        private Button TaoNutChinh(string chu, int rong, int cao)
        {
            Button nut = new Button
            {
                Text = chu,
                Size = new Size(rong, cao),
                BackColor = mauNavy,
                ForeColor = Color.White,
                Font = fontDam,
                FlatStyle = FlatStyle.Flat,
                Cursor = Cursors.Hand
            };
            nut.FlatAppearance.BorderSize = 1;
            nut.FlatAppearance.BorderColor = mauNavy;
            nut.FlatAppearance.MouseOverBackColor = mauNavyHover;
            return nut;
        }

        /// <summary>Dang ky toan bo su kien dieu khien, phim tat F12 va su kien tu luong Wi-Fi.</summary>
        private void GanSuKien()
        {
            btnTimIP.Click += delegate { TimVaKetNoi(false); };
            btnKetNoi.Click += BamNutKetNoi;
            btnStop.Click += BamDungKhanCap;

            uiM1.BtnChay.Click += delegate { ChayDongCo(NODE_1, (double)uiM1.NhapRpm.Value); };
            uiM1.BtnDung.Click += delegate { DungDongCo(NODE_1); };
            uiM1.BtnPid.Click += delegate { CapNhatPID(NODE_1, uiM1); };
            uiM2.BtnChay.Click += delegate { ChayDongCo(NODE_2, (double)uiM2.NhapRpm.Value); };
            uiM2.BtnDung.Click += delegate { DungDongCo(NODE_2); };
            uiM2.BtnPid.Click += delegate { CapNhatPID(NODE_2, uiM2); };

            btnLedTat.Click += delegate { ChonLED(0); };
            btnLedBat.Click += delegate { ChonLED(1); };
            btnLedNhay.Click += delegate { ChonLED(2); };

            btnTamDung.Click += BamTamDung;
            btnXoaDoThi.Click += delegate { XoaDoThi(); };
            btnXuatCsv.Click += BamXuatCsv;
            cboCuaSo.SelectedIndexChanged += DoiCuaSoDoThi;

            btnPing.Click += delegate { wifi.GuiPing(); };
            btnLuuLog.Click += BamLuuLog;
            btnXoaLog.Click += XoaLog;

            KeyDown += delegate (object sender, KeyEventArgs e)
            {
                if (e.KeyCode == Keys.F12)
                {
                    e.Handled = true;
                    BamDungKhanCap(sender, e);
                }
            };

            wifi.KhiCoTelemetry += NhanTelemetryUI;
            wifi.KhiCoChanDoan += NhanChanDoanUI;
            wifi.KhiCoLog += GhiLogUI;
            wifi.KhiMatKetNoi += BaoMatKetNoiUI;

            Shown += delegate { TimVaKetNoi(true); };
            FormClosing += delegate { wifi.Ngat(); };
        }

        /// <summary>Thay doi kich thuoc cua so truot cho ca hai bieu do.</summary>
        private void DoiCuaSoDoThi(object sender, EventArgs e)
        {
            if (cboCuaSo.SelectedIndex == 1)      { soDiemCuaSo = 100; }
            else if (cboCuaSo.SelectedIndex == 2) { soDiemCuaSo = 200; }
            else                                  { soDiemCuaSo = 40; }

            CatBotDiemDoThi(doThi1);
            CatBotDiemDoThi(doThi2);
            CapNhatTrucX(doThi1, chiSoMau * BUOC_TRUC_X_GIAY);
            CapNhatTrucX(doThi2, chiSoMau * BUOC_TRUC_X_GIAY);
        }

        /// <summary>Tam dung hoac tiep tuc cap nhat do thi ma khong ngat ket noi hay ghi CSV.</summary>
        private void BamTamDung(object sender, EventArgs e)
        {
            tamDungDoThi = !tamDungDoThi;
            if (tamDungDoThi)
            {
                btnTamDung.Text = "Tiếp tục";
                btnTamDung.BackColor = mauNavy;
                btnTamDung.ForeColor = Color.White;
                btnTamDung.FlatAppearance.BorderColor = mauNavy;
            }
            else
            {
                btnTamDung.Text = "Tạm dừng";
                btnTamDung.BackColor = mauNutNen;
                btnTamDung.ForeColor = mauChu;
                btnTamDung.FlatAppearance.BorderColor = mauNutVien;
            }
        }

        /// <summary>Xuat bo dem du lieu TELEM ra tep CSV ma hoa UTF-8.</summary>
        private void BamXuatCsv(object sender, EventArgs e)
        {
            List<string> banSao;
            lock (khoaCsv)
            {
                if (boDemCsv.Count == 0)
                {
                    MessageBox.Show("Chưa có dữ liệu giám sát để xuất CSV.", "Thông báo", MessageBoxButtons.OK, MessageBoxIcon.Information);
                    return;
                }
                banSao = new List<string>(boDemCsv);
            }

            using (SaveFileDialog dlg = new SaveFileDialog())
            {
                dlg.Filter = "Tệp CSV (*.csv)|*.csv";
                dlg.Title = "Xuất dữ liệu giám sát ra CSV";
                dlg.FileName = "du_lieu_can_pid_" + DateTime.Now.ToString("yyyyMMdd_HHmmss", CultureInfo.InvariantCulture) + ".csv";
                if (dlg.ShowDialog(this) != DialogResult.OK) { return; }

                try
                {
                    StringBuilder sb = new StringBuilder();
                    sb.AppendLine("ThoiGian_s,Dat1_RPM,Thuc1_RPM,PWM1_pct,Dat2_RPM,Thuc2_RPM,PWM2_pct,NhietDo_C,DoAm_pct");
                    for (int i = 0; i < banSao.Count; i++) { sb.AppendLine(banSao[i]); }
                    File.WriteAllText(dlg.FileName, sb.ToString(), Encoding.UTF8);
                    GhiLogUI("Đã xuất " + banSao.Count + " mẫu CSV tới: " + dlg.FileName);
                }
                catch (Exception ex)
                {
                    MessageBox.Show("Không lưu được tệp CSV:\n" + ex.Message, "Lỗi xuất tệp", MessageBoxButtons.OK, MessageBoxIcon.Error);
                }
            }
        }

        /// <summary>Luu toan bo noi dung hop nhat ky ra tep van ban.</summary>
        private void BamLuuLog(object sender, EventArgs e)
        {
            if (string.IsNullOrEmpty(txtLog.Text))
            {
                MessageBox.Show("Nhật ký hiện đang trống.", "Thông báo", MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }

            using (SaveFileDialog dlg = new SaveFileDialog())
            {
                dlg.Filter = "Tệp văn bản (*.txt)|*.txt|Tệp nhật ký (*.log)|*.log";
                dlg.Title = "Lưu nhật ký giao tiếp";
                dlg.FileName = "nhat_ky_can_" + DateTime.Now.ToString("yyyyMMdd_HHmmss", CultureInfo.InvariantCulture) + ".txt";
                if (dlg.ShowDialog(this) != DialogResult.OK) { return; }

                try
                {
                    File.WriteAllText(dlg.FileName, txtLog.Text, Encoding.UTF8);
                    GhiLogUI("Đã lưu nhật ký tới: " + dlg.FileName);
                }
                catch (Exception ex)
                {
                    MessageBox.Show("Không lưu được nhật ký:\n" + ex.Message, "Lỗi lưu tệp", MessageBoxButtons.OK, MessageBoxIcon.Error);
                }
            }
        }

        /// <summary>Xoa bo dem nhat ky giao tiep.</summary>
        private void XoaLog(object sender, EventArgs e)
        {
            hangDoiLog.Clear();
            txtLog.Clear();
        }

        /// <summary>Dat gia tri toc do muc tieu va gui lenh chay dong co qua Wi-Fi TCP.</summary>
        private void ChayDongCo(int node, double rpm)
        {
            if (node == NODE_1)
            {
                dat1 = rpm;
                DongBoNhapTocDo(uiM1, rpm);
            }
            else
            {
                dat2 = rpm;
                DongBoNhapTocDo(uiM2, rpm);
            }
            wifi.GuiTocDo(node, rpm, true);
        }

        /// <summary>Dua toc do muc tieu ve 0 va gui lenh phanh dung mot dong co.</summary>
        private void DungDongCo(int node)
        {
            if (node == NODE_1) { dat1 = 0.0; }
            else { dat2 = 0.0; }
            wifi.GuiTocDo(node, 0.0, false);
        }

        /// <summary>Dong bo o so va thanh truot toc do khi goi tu nut thu bac thang.</summary>
        private static void DongBoNhapTocDo(KhoiDongCoUI ui, double rpm)
        {
            ui.DangDongBo = true;
            decimal val = (decimal)Math.Max(-130.0, Math.Min(130.0, rpm));
            ui.NhapRpm.Value = val;
            int tv = (int)Math.Round(val);
            ui.ThanhTruot.Value = Math.Max(ui.ThanhTruot.Minimum, Math.Min(ui.ThanhTruot.Maximum, tv));
            ui.DangDongBo = false;
        }

        /// <summary>Chon che do LED PB12 tren Slave 1 va gui lenh ngay.</summary>
        private void ChonLED(int cheDo)
        {
            cheDoLed = cheDo;
            CapNhatNutLED(cheDo);
            wifi.GuiLED(cheDo);
        }

        /// <summary>Doi mau nut LED dang chon theo mau xanh navy ky thuat.</summary>
        private void ToMauNutLED(Button nut, bool chon)
        {
            if (chon)
            {
                nut.BackColor = mauNavy;
                nut.ForeColor = Color.White;
                nut.Font = fontDam;
                nut.FlatAppearance.BorderColor = mauNavy;
                nut.FlatAppearance.MouseOverBackColor = mauNavyHover;
            }
            else
            {
                nut.BackColor = mauNutNen;
                nut.ForeColor = mauChu;
                nut.Font = fontThuong;
                nut.FlatAppearance.BorderColor = mauNutVien;
                nut.FlatAppearance.MouseOverBackColor = mauNutHover;
            }
        }

        /// <summary>Dong bo trang thai ba nut che do LED PB12.</summary>
        private void CapNhatNutLED(int cheDo)
        {
            ToMauNutLED(btnLedTat, cheDo == 0);
            ToMauNutLED(btnLedBat, cheDo == 1);
            ToMauNutLED(btnLedNhay, cheDo == 2);
        }

        /// <summary>Xoa toan bo du lieu tren hai bieu do va dat lai bo loc EMA.</summary>
        private void XoaDoThi()
        {
            doThi1.Series[0].Points.Clear();
            doThi1.Series[1].Points.Clear();
            doThi2.Series[0].Points.Clear();
            doThi2.Series[1].Points.Clear();
            chiSoMau = 0;
            demGoi = 0;
            muot1 = 0.0;
            muot2 = 0.0;
            CapNhatTrucX(doThi1, 0.0);
            CapNhatTrucX(doThi2, 0.0);
        }

        /// <summary>Cap nhat trang thai nut Ket noi va khoa o IP khi ket noi dang mo.</summary>
        private void CapNhatNutKetNoi()
        {
            bool daNoi = wifi.DangKetNoi;
            txtIP.Enabled = !daNoi;
            txtPort.Enabled = !daNoi;
            btnTimIP.Enabled = !daNoi && !dangTim;

            if (daNoi)
            {
                btnKetNoi.Text = "Ngắt kết nối";
                btnKetNoi.BackColor = mauNutNen;
                btnKetNoi.ForeColor = mauChu;
                btnKetNoi.FlatAppearance.BorderColor = mauNutVien;
                btnKetNoi.FlatAppearance.MouseOverBackColor = mauNutHover;
                lblTrangThaiWifi.Text = "● Đã kết nối";
                lblTrangThaiWifi.ForeColor = mauXanhLa;
            }
            else
            {
                btnKetNoi.Text = "Kết nối";
                btnKetNoi.BackColor = mauNavy;
                btnKetNoi.ForeColor = Color.White;
                btnKetNoi.FlatAppearance.BorderColor = mauNavy;
                btnKetNoi.FlatAppearance.MouseOverBackColor = mauNavyHover;
                lblTrangThaiWifi.Text = dangTim ? "◌ Đang tìm..." : "○ Chưa kết nối";
                lblTrangThaiWifi.ForeColor = mauChuPhu;
            }
        }

        /// <summary>Chay luong nen tim IP ESP32 qua UDP 5001 / quet LAN va tu ket noi neu duoc yeu cau.</summary>
        private void TimVaKetNoi(bool tuDongNoi)
        {
            if (dangTim || wifi.DangKetNoi) { return; }

            dangTim = true;
            btnTimIP.Text = "Đang tìm...";
            CapNhatNutKetNoi();
            tssWifi.Text = "Wi-Fi: Đang dò tìm ESP32...";
            GhiLogUI("Đang dò tìm ESP32 qua Wi-Fi (UDP 5001 / TCP 5000)...");

            Thread t = new Thread(delegate ()
            {
                string ip;
                int cong;
                bool thay = QuanLyKetNoiWiFi.TimIP(CHO_TIM_IP_MS, out ip, out cong);

                if (IsDisposed == false)
                {
                    BeginInvoke(new Action(delegate
                    {
                        dangTim = false;
                        btnTimIP.Text = "Tìm IP";
                        CapNhatNutKetNoi();

                        if (thay)
                        {
                            txtIP.Text = ip;
                            txtPort.Text = cong.ToString(CultureInfo.InvariantCulture);
                            GhiLogUI("Tìm thấy ESP32 tại " + ip + ":" + cong);

                            if (tuDongNoi && wifi.DangKetNoi == false) { MoKetNoi(true); }
                            else { tssWifi.Text = "Wi-Fi: Sẵn sàng (" + ip + ")"; }
                        }
                        else
                        {
                            tssWifi.Text = "Wi-Fi: Chưa tìm thấy ESP32";
                            GhiLogUI("Không tìm thấy ESP32 trong mạng nội bộ. Kiểm tra Wi-Fi 2.4 GHz.");
                        }
                    }));
                }
            });
            t.IsBackground = true;
            t.Start();
        }

        /// <summary>Mo ket noi TCP toi dia chi IP va cong tren thanh tren.</summary>
        private void MoKetNoi(bool tuDong)
        {
            string ip = txtIP.Text.Trim();
            int cong;

            if (string.IsNullOrWhiteSpace(ip) ||
                int.TryParse(txtPort.Text.Trim(), NumberStyles.Integer, CultureInfo.InvariantCulture, out cong) == false ||
                cong <= 0 || cong > 65535)
            {
                if (!tuDong) { MessageBox.Show("Địa chỉ IP hoặc cổng TCP không hợp lệ.", "Lỗi nhập liệu"); }
                return;
            }

            try
            {
                if (wifi.KetNoi(ip, cong))
                {
                    tssWifi.Text = "Wi-Fi: " + ip + ":" + cong;
                    tssWifi.ForeColor = mauXanhLa;
                    CapNhatNutKetNoi();
                }
            }
            catch (Exception ex)
            {
                tssWifi.Text = "Wi-Fi: Kết nối thất bại";
                tssWifi.ForeColor = mauDoChu;
                GhiLogUI("Không kết nối được tới " + ip + ":" + cong + " - " + ex.Message);
                if (!tuDong)
                {
                    MessageBox.Show("Không kết nối được Wi-Fi tới " + ip + ":" + cong + "\n" + ex.Message, "Lỗi kết nối");
                }
            }
        }

        /// <summary>Cap nhat giao dien khi mat ket noi Wi-Fi TCP dot ngot.</summary>
        private void BaoMatKetNoiUI()
        {
            if (IsDisposed) { return; }
            if (InvokeRequired) { BeginInvoke(new Action(BaoMatKetNoiUI)); return; }

            tssWifi.Text = "Wi-Fi: Mất kết nối";
            tssWifi.ForeColor = mauDoChu;
            tssCan.Text = "CAN Bus: Đã ngắt";
            tssCan.ForeColor = mauDoChu;
            CapNhatHuyHieuNode(uiM1.TrangThai, false);
            CapNhatHuyHieuNode(uiM2.TrangThai, false);
            CapNhatNutKetNoi();
        }

        /// <summary>Xu ly su kien bam nut Ket noi hoac Ngat ket noi Wi-Fi.</summary>
        private void BamNutKetNoi(object sender, EventArgs e)
        {
            if (wifi.DangKetNoi)
            {
                wifi.Ngat();
                tssWifi.Text = "Wi-Fi: Đã ngắt kết nối";
                tssWifi.ForeColor = mauChu;
                tssCan.Text = "CAN Bus: Đã ngắt";
                tssCan.ForeColor = mauChuPhu;
                CapNhatHuyHieuNode(uiM1.TrangThai, false);
                CapNhatHuyHieuNode(uiM2.TrangThai, false);
                CapNhatNutKetNoi();
                return;
            }
            MoKetNoi(false);
        }

        /// <summary>Gui lenh dung khan cap STOP cho ca hai dong co.</summary>
        private void BamDungKhanCap(object sender, EventArgs e)
        {
            dat1 = 0.0;
            dat2 = 0.0;
            wifi.GuiStop();
        }

        /// <summary>Kiem tra hop le va gui he so Kp, Ki, Kd xuong nut Slave tuong ung.</summary>
        private void CapNhatPID(int node, KhoiDongCoUI ui)
        {
            CultureInfo chuan = CultureInfo.InvariantCulture;
            double kp, ki, kd;

            if (double.TryParse(ui.Kp.Text, NumberStyles.Float, chuan, out kp) == false ||
                double.TryParse(ui.Ki.Text, NumberStyles.Float, chuan, out ki) == false ||
                double.TryParse(ui.Kd.Text, NumberStyles.Float, chuan, out kd) == false)
            {
                MessageBox.Show("Giá trị Kp, Ki, Kd không hợp lệ (dùng dấu chấm thập phân).", "Lỗi nhập liệu");
                return;
            }

            wifi.GuiPID(node, kp, ki, kd);
        }

        /// <summary>Phan tich chuoi CANDIAG va cap nhat 8 thanh ghi tren Tab 3 cung StatusStrip.</summary>
        private void NhanChanDoanUI(string dong)
        {
            if (IsDisposed) { return; }
            if (InvokeRequired) { BeginInvoke(new Action<string>(NhanChanDoanUI), dong); return; }

            DuLieuChanDoan d;
            if (DuLieuChanDoan.PhanTich(dong, out d))
            {
                bool on = (d.State == "RUN" && d.TxErr == 0);
                lblRegState.Text = d.State;
                lblRegState.ForeColor = on ? mauXanhLa : mauDoChu;
                lblRegRx.Text = d.Rx.ToString(CultureInfo.InvariantCulture);
                lblRegTxOk.Text = d.TxOk.ToString(CultureInfo.InvariantCulture);
                lblRegTxErr.Text = d.TxErr.ToString(CultureInfo.InvariantCulture);
                lblRegTxErr.ForeColor = d.TxErr == 0 ? mauChu : mauDoChu;
                lblRegTec.Text = d.Tec.ToString(CultureInfo.InvariantCulture);
                lblRegTec.ForeColor = d.Tec == 0 ? mauChu : mauDoChu;
                lblRegRec.Text = d.Rec.ToString(CultureInfo.InvariantCulture);
                lblRegBerr.Text = d.Berr.ToString(CultureInfo.InvariantCulture);
                lblRegBerr.ForeColor = d.Berr == 0 ? mauChu : mauDoChu;
                lblRegLast.Text = d.LastId;

                tssCan.Text = string.Format(CultureInfo.InvariantCulture, "CAN Bus: {0}  (RX: {1}  •  Lỗi TX: {2})", d.State, d.Rx, d.TxErr);
                tssCan.ForeColor = on ? mauXanhLa : mauDoChu;
            }

            if (chkHienCanDiag.Checked)
            {
                GhiLogUI("[CANDIAG] " + dong);
            }
        }

        /// <summary>Cap nhat nhan trang thai truc tuyen / mat ket noi gon sach.</summary>
        private void CapNhatHuyHieuNode(Label nhan, bool online)
        {
            if (online)
            {
                nhan.Text = "● Trực tuyến";
                nhan.ForeColor = mauXanhLa;
            }
            else
            {
                nhan.Text = "○ Mất kết nối";
                nhan.ForeColor = mauDoChu;
            }
        }

        /// <summary>Cap nhat gia tri thoi gian thuc tren cot trai, bo dem CSV va hai bieu do.</summary>
        private void NhanTelemetryUI(DuLieuGiamSat dl)
        {
            if (IsDisposed) { return; }
            if (InvokeRequired) { BeginInvoke(new Action<DuLieuGiamSat>(NhanTelemetryUI), dl); return; }

            CapNhatHuyHieuNode(uiM1.TrangThai, dl.S1.Online);
            CapNhatHuyHieuNode(uiM2.TrangThai, dl.S2.Online);

            uiM1.RpmLon.Text = string.Format(CultureInfo.InvariantCulture, "{0:0.0}", dl.S1.Rpm);
            uiM1.DongPhu.Text = string.Format(CultureInfo.InvariantCulture, "Đặt: {0:0.0}  •  Sai số: {1:+0.0;-0.0;0.0} RPM", dat1, dat1 - dl.S1.Rpm);
            uiM1.PwmSo.Text = string.Format(CultureInfo.InvariantCulture, "{0:0.0} %", dl.S1.Pwm);
            uiM1.PwmThanh.GiaTri = dl.S1.Pwm;
            lblLedPhanHoi.Text = (dl.S1.Led != 0) ? "Đang sáng" : "Đang tắt";
            lblLedPhanHoi.ForeColor = (dl.S1.Led != 0) ? mauNavy : mauChuPhu;

            uiM2.RpmLon.Text = string.Format(CultureInfo.InvariantCulture, "{0:0.0}", dl.S2.Rpm);
            uiM2.DongPhu.Text = string.Format(CultureInfo.InvariantCulture, "Đặt: {0:0.0}  •  Sai số: {1:+0.0;-0.0;0.0} RPM", dat2, dat2 - dl.S2.Rpm);
            uiM2.PwmSo.Text = string.Format(CultureInfo.InvariantCulture, "{0:0.0} %", dl.S2.Pwm);
            uiM2.PwmThanh.GiaTri = dl.S2.Pwm;
            lblNhietDo.Text = string.Format(CultureInfo.InvariantCulture, "{0} °C", dl.S2.NhietDo);
            lblDoAm.Text = string.Format(CultureInfo.InvariantCulture, "{0} %", dl.S2.DoAm);

            // Ghi nhan bo dem CSV (moi goi 20 ms)
            thoiGianCsv += 0.02;
            int tongMauCsv;
            lock (khoaCsv)
            {
                if (boDemCsv.Count < SO_MAU_CSV_TOI_DA)
                {
                    boDemCsv.Add(string.Format(
                        CultureInfo.InvariantCulture,
                        "{0:0.00},{1:0.0},{2:0.0},{3:0.0},{4:0.0},{5:0.0},{6:0.0},{7},{8}",
                        thoiGianCsv, dat1, dl.S1.Rpm, dl.S1.Pwm, dat2, dl.S2.Rpm, dl.S2.Pwm, dl.S2.NhietDo, dl.S2.DoAm
                    ));
                }
                tongMauCsv = boDemCsv.Count;
            }
            if ((tongMauCsv % 10) == 0 || tongMauCsv == 1)
            {
                tssCsv.Text = "CSV: " + tongMauCsv.ToString(CultureInfo.InvariantCulture) + " mẫu";
            }

            // Cap nhat bo loc EMA va ve bieu do
            muot1 = (ALPHA_EMA * dl.S1.Rpm) + ((1.0 - ALPHA_EMA) * muot1);
            muot2 = (ALPHA_EMA * dl.S2.Rpm) + ((1.0 - ALPHA_EMA) * muot2);
            if (Math.Abs(dl.S1.Rpm) < 0.2 && Math.Abs(muot1) < 0.5) { muot1 = 0.0; }
            if (Math.Abs(dl.S2.Rpm) < 0.2 && Math.Abs(muot2) < 0.5) { muot2 = 0.0; }

            if (tamDungDoThi) { return; }

            demGoi++;
            if (demGoi >= CHIA_MAU_DO_THI)
            {
                demGoi = 0;
                chiSoMau++;
                double tGiay = chiSoMau * BUOC_TRUC_X_GIAY;
                ThemDiemDoThi(doThi1, tGiay, dat1, chkLocEma.Checked ? muot1 : dl.S1.Rpm);
                ThemDiemDoThi(doThi2, tGiay, dat2, chkLocEma.Checked ? muot2 : dl.S2.Rpm);
            }
        }

        /// <summary>Them diem moi len do thi va dich chuyen cua so truot.</summary>
        private void ThemDiemDoThi(Chart bd, double tGiay, double dat, double thuc)
        {
            bd.Series[0].Points.AddXY(tGiay, dat);
            bd.Series[1].Points.AddXY(tGiay, thuc);
            CatBotDiemDoThi(bd);
            CapNhatTrucX(bd, tGiay);
        }

        /// <summary>Giu so diem toi da tren do thi dung bang kich thuoc cua so hien tai.</summary>
        private void CatBotDiemDoThi(Chart bd)
        {
            while (bd.Series[0].Points.Count > soDiemCuaSo)
            {
                bd.Series[0].Points.RemoveAt(0);
                bd.Series[1].Points.RemoveAt(0);
            }
        }

        /// <summary>Cap nhat pham vi truc X cua bieu do.</summary>
        private void CapNhatTrucX(Chart bd, double tGiay)
        {
            ChartArea vung = bd.ChartAreas[0];
            double cuaSo = soDiemCuaSo * BUOC_TRUC_X_GIAY;
            if (tGiay > cuaSo)
            {
                vung.AxisX.Minimum = Math.Round(tGiay - cuaSo, 1);
                vung.AxisX.Maximum = Math.Round(tGiay, 1);
            }
            else
            {
                vung.AxisX.Minimum = 0.0;
                vung.AxisX.Maximum = cuaSo;
            }
        }

        /// <summary>Ghi mot dong nhat ky kem moc thoi gian va gioi han toi da 500 dong.</summary>
        private void GhiLogUI(string dong)
        {
            if (IsDisposed) { return; }
            if (InvokeRequired) { BeginInvoke(new Action<string>(GhiLogUI), dong); return; }

            string gio = DateTime.Now.ToString("HH:mm:ss", CultureInfo.InvariantCulture);
            hangDoiLog.Enqueue("[" + gio + "] " + dong);
            while (hangDoiLog.Count > SO_DONG_LOG_TOI_DA)
            {
                hangDoiLog.Dequeue();
            }

            if (hangDoiLog.Count == SO_DONG_LOG_TOI_DA)
            {
                StringBuilder sb = new StringBuilder();
                foreach (string d in hangDoiLog) { sb.AppendLine(d); }
                txtLog.Text = sb.ToString();
                txtLog.SelectionStart = txtLog.TextLength;
                txtLog.ScrollToCaret();
            }
            else
            {
                txtLog.AppendText("[" + gio + "] " + dong + Environment.NewLine);
            }
        }
    }
}
