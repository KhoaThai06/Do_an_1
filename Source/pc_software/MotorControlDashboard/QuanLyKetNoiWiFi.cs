using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Text;
using System.Threading;

namespace MotorControlDashboard
{
    /// <summary>Quan ly ket noi Wi-Fi TCP (cong 5000) va do tim IP ESP32 (UDP 5001 / quet LAN).</summary>
    public class QuanLyKetNoiWiFi
    {
        private const int CONG_TCP_MAC_DINH = 5000;
        private const int CONG_UDP_MAC_DINH = 5001;
        private const int TIMEOUT_KET_NOI_MS = 3000;
        private const int TIMEOUT_QUET_LAN_MS = 1200;
        private const int KICH_THUOC_DOC = 512;

        private TcpClient tcp;
        private NetworkStream luong;
        private Thread luongDoc;
        private readonly object khoa = new object();
        private readonly StringBuilder boDem = new StringBuilder();
        private volatile bool chuDongNgat = false;

        public event Action<DuLieuGiamSat> KhiCoTelemetry;
        public event Action<string> KhiCoChanDoan;
        public event Action<string> KhiCoLog;
        public event Action KhiMatKetNoi;

        /// <summary>Kiem tra trang thai ket noi TCP hien tai toi ESP32.</summary>
        public bool DangKetNoi
        {
            get { return (tcp != null && tcp.Connected && luong != null); }
        }

        /// <summary>Giai phong tai nguyen IDisposable an toan ma khong phat sinh ngoai le.</summary>
        private static void DongAnToan(IDisposable obj)
        {
            if (obj == null)
            {
                return;
            }
            try { obj.Dispose(); }
            catch { }
        }

        /// <summary>Mo ket noi TCP toi ESP32 (timeout 3 s, bat NoDelay) va khoi chay luong doc nen.</summary>
        public bool KetNoi(string ip, int cong)
        {
            Ngat();

            if (string.IsNullOrWhiteSpace(ip) || cong <= 0 || cong > 65535)
            {
                return false;
            }

            TcpClient moi = new TcpClient();
            try
            {
                IAsyncResult ar = moi.BeginConnect(ip.Trim(), cong, null, null);
                if (ar.AsyncWaitHandle.WaitOne(TIMEOUT_KET_NOI_MS, false) == false)
                {
                    DongAnToan(moi);
                    throw new TimeoutException("Het thoi gian cho ket noi TCP (3 giay).");
                }

                moi.EndConnect(ar);
                moi.NoDelay = true;

                tcp = moi;
                luong = tcp.GetStream();
                chuDongNgat = false;

                luongDoc = new Thread(VongLapDoc);
                luongDoc.IsBackground = true;
                luongDoc.Start();

                BaoLog("Da ket noi Wi-Fi TCP toi " + ip.Trim() + ":" + cong);
                return true;
            }
            catch
            {
                DongAnToan(moi);
                throw;
            }
        }

        /// <summary>Dong ket noi TCP, giai phong luong mang va xoa bo dem nhan.</summary>
        public void Ngat()
        {
            bool daMo = (tcp != null);
            chuDongNgat = true;

            lock (khoa)
            {
                DongAnToan(luong);
                luong = null;
                DongAnToan(tcp);
                tcp = null;
                boDem.Clear();
            }

            if (daMo)
            {
                BaoLog("Da ngat ket noi Wi-Fi TCP");
            }
        }

        /// <summary>Lang nghe goi UDP broadcast 5001 de tim IP ESP32; du phong quet LAN cong 5000.</summary>
        public static bool TimIP(int choMs, out string ip, out int cong)
        {
            ip = string.Empty;
            cong = CONG_TCP_MAC_DINH;

            UdpClient udp = null;
            try
            {
                udp = new UdpClient();
                udp.Client.SetSocketOption(SocketOptionLevel.Socket, SocketOptionName.ReuseAddress, true);
                udp.Client.Bind(new IPEndPoint(IPAddress.Any, CONG_UDP_MAC_DINH));
                udp.EnableBroadcast = true;
                udp.Client.ReceiveTimeout = choMs;

                IPEndPoint nguon = new IPEndPoint(IPAddress.Any, 0);
                DateTime han = DateTime.UtcNow.AddMilliseconds(choMs);

                while (DateTime.UtcNow < han)
                {
                    string tin = Encoding.ASCII.GetString(udp.Receive(ref nguon)).Trim();
                    if (tin.StartsWith("ESP32_DOAN1,", StringComparison.Ordinal))
                    {
                        string[] t = tin.Split(',');
                        if (t.Length >= 3)
                        {
                            int congDoc;
                            if (int.TryParse(t[2], NumberStyles.Integer, CultureInfo.InvariantCulture, out congDoc))
                            {
                                cong = congDoc;
                            }
                            ip = t[1].Trim();
                            return true;
                        }
                    }
                }
            }
            catch (SocketException) { }
            catch (ObjectDisposedException) { }
            finally
            {
                DongAnToan(udp);
            }

            return QuetLAN(CONG_TCP_MAC_DINH, out ip);
        }

        /// <summary>Luu thong tin mot ket noi thu nghiem khi quet song song dai IP mang LAN.</summary>
        private class MucQuet
        {
            public string IP;
            public TcpClient Client;
            public IAsyncResult KetQua;
        }

        /// <summary>Quet song song cac dia chi .1..254 trong mang LAN de tim cong TCP 5000 cua ESP32.</summary>
        private static bool QuetLAN(int cong, out string ip)
        {
            ip = string.Empty;
            List<MucQuet> ds = new List<MucQuet>();

            try
            {
                foreach (string prefix in LayPrefixLAN())
                {
                    for (int i = 1; i <= 254; i++)
                    {
                        string ipThu = prefix + "." + i.ToString(CultureInfo.InvariantCulture);
                        TcpClient c = new TcpClient();
                        try
                        {
                            ds.Add(new MucQuet
                            {
                                IP = ipThu,
                                Client = c,
                                KetQua = c.BeginConnect(ipThu, cong, null, null)
                            });
                        }
                        catch
                        {
                            DongAnToan(c);
                        }
                    }
                }

                if (ds.Count > 0)
                {
                    Thread.Sleep(TIMEOUT_QUET_LAN_MS);
                    foreach (MucQuet m in ds)
                    {
                        if (m.KetQua.IsCompleted && m.Client.Connected)
                        {
                            ip = m.IP;
                            return true;
                        }
                    }
                }
            }
            finally
            {
                foreach (MucQuet m in ds)
                {
                    DongAnToan(m.Client);
                }
            }

            return false;
        }

        /// <summary>Lay danh sach 3 octet dau (prefix /24) cua cac card mang IPv4 dang hoat dong.</summary>
        private static List<string> LayPrefixLAN()
        {
            List<string> kq = new List<string>();

            foreach (NetworkInterface card in NetworkInterface.GetAllNetworkInterfaces())
            {
                if (card.OperationalStatus != OperationalStatus.Up ||
                    card.NetworkInterfaceType == NetworkInterfaceType.Loopback)
                {
                    continue;
                }

                foreach (UnicastIPAddressInformation d in card.GetIPProperties().UnicastAddresses)
                {
                    if (d.Address.AddressFamily != AddressFamily.InterNetwork)
                    {
                        continue;
                    }

                    string s = d.Address.ToString();
                    if (s.StartsWith("127.", StringComparison.Ordinal) ||
                        s.StartsWith("169.254.", StringComparison.Ordinal))
                    {
                        continue;
                    }

                    int cham = s.LastIndexOf('.');
                    if (cham > 0)
                    {
                        string prefix = s.Substring(0, cham);
                        if (kq.Contains(prefix) == false)
                        {
                            kq.Add(prefix);
                        }
                    }
                }
            }

            return kq;
        }

        /// <summary>Gui lenh dat van toc ASCII: SPD,node,rpm,0|1.</summary>
        public bool GuiTocDo(int node, double rpm, bool chay)
        {
            int co = chay ? 1 : 0;
            return GuiDong(string.Format(CultureInfo.InvariantCulture, "SPD,{0},{1:0.0},{2}", node, rpm, co));
        }

        /// <summary>Gui lenh cap nhat he so PID ASCII: PID,node,kp,ki,kd.</summary>
        public bool GuiPID(int node, double kp, double ki, double kd)
        {
            return GuiDong(string.Format(CultureInfo.InvariantCulture,
                                         "PID,{0},{1:0.00},{2:0.00},{3:0.000}", node, kp, ki, kd));
        }

        /// <summary>Gui lenh dieu khien che do LED PB12 tren Slave 1: LED,0|1|2.</summary>
        public bool GuiLED(int cheDo)
        {
            return GuiDong(string.Format(CultureInfo.InvariantCulture, "LED,{0}", cheDo));
        }

        /// <summary>Gui lenh dung khan cap ca hai dong co (STOP).</summary>
        public bool GuiStop()
        {
            return GuiDong("STOP");
        }

        /// <summary>Gui lenh kiem tra ket noi hai node Slave (PING).</summary>
        public bool GuiPing()
        {
            return GuiDong("PING");
        }

        /// <summary>Truyen mot dong lenh ASCII ket thuc bang '\n' qua luong TCP an toan da luong.</summary>
        private bool GuiDong(string lenh)
        {
            if (DangKetNoi == false)
            {
                BaoLog("Chua ket noi Wi-Fi TCP, khong gui duoc lenh: " + lenh);
                return false;
            }

            try
            {
                byte[] data = Encoding.ASCII.GetBytes(lenh + "\n");
                lock (khoa)
                {
                    if (luong == null)
                    {
                        return false;
                    }
                    luong.Write(data, 0, data.Length);
                    luong.Flush();
                }
                BaoLog("[PC -> Wi-Fi] " + lenh);
                return true;
            }
            catch (Exception ex)
            {
                BaoLog("Loi gui Wi-Fi TCP: " + ex.Message);
                return false;
            }
        }

        /// <summary>Vong lap luong nen doc du lieu lien tuc tu socket TCP va phat hien mat ket noi.</summary>
        private void VongLapDoc()
        {
            byte[] buf = new byte[KICH_THUOC_DOC];

            try
            {
                while (chuDongNgat == false)
                {
                    NetworkStream s = luong;
                    if (s == null)
                    {
                        break;
                    }

                    int n = s.Read(buf, 0, buf.Length);
                    if (n <= 0)
                    {
                        break;
                    }

                    TachBoDem(Encoding.ASCII.GetString(buf, 0, n));
                }
            }
            catch (IOException) { }
            catch (ObjectDisposedException) { }
            catch (Exception ex)
            {
                if (chuDongNgat == false)
                {
                    BaoLog("Loi doc Wi-Fi TCP: " + ex.Message);
                }
            }

            if (chuDongNgat == false)
            {
                Ngat();
                BaoLog("Mat ket noi Wi-Fi TCP tu ESP32");
                if (KhiMatKetNoi != null)
                {
                    KhiMatKetNoi();
                }
            }
        }

        /// <summary>Ghep du lieu TCP moi nhan vao bo dem va cat tung dong hoan chinh theo ky tu '\n'.</summary>
        private void TachBoDem(string moi)
        {
            lock (khoa)
            {
                boDem.Append(moi);
                while (true)
                {
                    string s = boDem.ToString();
                    int nl = s.IndexOf('\n');
                    if (nl < 0)
                    {
                        break;
                    }

                    string dong = s.Substring(0, nl).Trim();
                    boDem.Remove(0, nl + 1);

                    if (dong.Length > 0)
                    {
                        PhanLoaiDong(dong);
                    }
                }
            }
        }

        /// <summary>Phan loai dong ASCII nhan duoc thanh du lieu TELEM, CANDIAG hoac nhat ky.</summary>
        private void PhanLoaiDong(string dong)
        {
            DuLieuGiamSat dl;
            if (DuLieuGiamSat.PhanTich(dong, out dl))
            {
                if (KhiCoTelemetry != null)
                {
                    KhiCoTelemetry(dl);
                }
            }
            else if (dong.StartsWith("CANDIAG,", StringComparison.Ordinal))
            {
                if (KhiCoChanDoan != null)
                {
                    KhiCoChanDoan(dong);
                }
            }
            else
            {
                BaoLog("[ESP32 -> PC] " + dong);
            }
        }

        /// <summary>Phat su kien thong bao mot dong nhat ky len giao dien.</summary>
        private void BaoLog(string tin)
        {
            if (KhiCoLog != null)
            {
                KhiCoLog(tin);
            }
        }
    }
}
