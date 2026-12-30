using System;
using System.Globalization;
using System.IO.Ports;
using System.Text;

namespace MotorControlDashboard
{
    public class QuanLyCongSerial
    {
        private const int TOC_DO_BAUD_MAC_DINH = 115200;
        private const int SO_BIT_DU_LIEU = 8;

        private SerialPort congSerial;
        private readonly object khoaBoDem = new object();
        private readonly StringBuilder boDemNhan = new StringBuilder();

        public event Action<DuLieuGiamSat> KhiNhanDuLieuTelemetry;
        public event Action<string> KhiCoDongNhatKy;

        public bool DangKetNoi
        {
            get
            {
                if (congSerial != null && congSerial.IsOpen)
                {
                    return true;
                }
                return false;
            }
        }

        public static string[] LayDanhSachCongCOM()
        {
            return SerialPort.GetPortNames();
        }

        public bool KetNoi(string tenCong)
        {
            NgatKetNoi();

            if (string.IsNullOrWhiteSpace(tenCong))
            {
                return false;
            }

            congSerial = new SerialPort();
            congSerial.PortName = tenCong;
            congSerial.BaudRate = TOC_DO_BAUD_MAC_DINH;
            congSerial.DataBits = SO_BIT_DU_LIEU;
            congSerial.Parity = Parity.None;
            congSerial.StopBits = StopBits.One;
            congSerial.Encoding = Encoding.ASCII;
            congSerial.NewLine = "\n";
            congSerial.DataReceived += XuLyKhiCoDuLieuDen;

            congSerial.Open();
            GhiNhatKy("Da ket noi cong " + tenCong + " @ 115200 bps");
            return true;
        }

        public void NgatKetNoi()
        {
            if (congSerial != null)
            {
                congSerial.DataReceived -= XuLyKhiCoDuLieuDen;
                if (congSerial.IsOpen)
                {
                    congSerial.Close();
                    GhiNhatKy("Da ngat ket noi cong COM");
                }
                congSerial.Dispose();
                congSerial = null;
            }

            lock (khoaBoDem)
            {
                boDemNhan.Clear();
            }
        }

        public bool GuiLenhTocDo(int maNode, double tocDoRpm, bool choPhepChay)
        {
            int coChoPhep = 0;
            if (choPhepChay)
            {
                coChoPhep = 1;
            }

            string lenh = string.Format(CultureInfo.InvariantCulture,
                                        "SPD,{0},{1:0.0},{2}", maNode, tocDoRpm, coChoPhep);
            return GuiDongLenh(lenh);
        }

        public bool GuiLenhPID(int maNode, double kp, double ki, double kd)
        {
            string lenh = string.Format(CultureInfo.InvariantCulture,
                                        "PID,{0},{1:0.00},{2:0.00},{3:0.000}", maNode, kp, ki, kd);
            return GuiDongLenh(lenh);
        }

        public bool GuiLenhLED(int cheDoLed)
        {
            string lenh = string.Format(CultureInfo.InvariantCulture, "LED,{0}", cheDoLed);
            return GuiDongLenh(lenh);
        }

        public bool GuiLenhDungKhanCap()
        {
            return GuiDongLenh("STOP");
        }

        public bool GuiLenhPing()
        {
            return GuiDongLenh("PING");
        }

        private bool GuiDongLenh(string noiDung)
        {
            if (DangKetNoi == false)
            {
                GhiNhatKy("Chua ket noi cong COM, khong gui duoc lenh: " + noiDung);
                return false;
            }

            try
            {
                congSerial.WriteLine(noiDung);
                GhiNhatKy("[PC -> ESP32] " + noiDung);
                return true;
            }
            catch (Exception ex)
            {
                GhiNhatKy("Loi gui UART: " + ex.Message);
                return false;
            }
        }

        private void XuLyKhiCoDuLieuDen(object sender, SerialDataReceivedEventArgs e)
        {
            if (congSerial == null || congSerial.IsOpen == false)
            {
                return;
            }

            try
            {
                string chuoiMoi = congSerial.ReadExisting();
                lock (khoaBoDem)
                {
                    boDemNhan.Append(chuoiMoi);
                    while (true)
                    {
                        string toanBo = boDemNhan.ToString();
                        int viTriXuongDong = toanBo.IndexOf('\n');
                        if (viTriXuongDong < 0)
                        {
                            break;
                        }

                        string motDong = toanBo.Substring(0, viTriXuongDong).Trim();
                        boDemNhan.Remove(0, viTriXuongDong + 1);

                        if (motDong.Length > 0)
                        {
                            XuLyMotDongNhan(motDong);
                        }
                    }
                }
            }
            catch (Exception)
            {
            }
        }

        private void XuLyMotDongNhan(string dong)
        {
            DuLieuGiamSat duLieu;
            if (DuLieuGiamSat.PhanTichChuoiTelemetry(dong, out duLieu))
            {
                if (KhiNhanDuLieuTelemetry != null)
                {
                    KhiNhanDuLieuTelemetry(duLieu);
                }
            }
            else
            {
                GhiNhatKy("[ESP32 -> PC] " + dong);
            }
        }

        private void GhiNhatKy(string thongBao)
        {
            if (KhiCoDongNhatKy != null)
            {
                KhiCoDongNhatKy(thongBao);
            }
        }
    }
}
