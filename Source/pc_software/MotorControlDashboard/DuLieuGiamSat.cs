using System;
using System.Globalization;

namespace MotorControlDashboard
{
    /// <summary>Luu trang thai van hanh thoi gian thuc cua mot node STM32 Slave.</summary>
    public class TrangThaiNode
    {
        public bool Online;
        public double Rpm;
        public double Pwm;
        public int Led;
        public int NhietDo;
        public int DoAm;
    }

    /// <summary>Goi du lieu giam sat TELEM (12 truong) giai ma tu ESP32 Master.</summary>
    public class DuLieuGiamSat
    {
        private const int SO_TRUONG_TELEM = 12;

        public TrangThaiNode S1 = new TrangThaiNode();
        public TrangThaiNode S2 = new TrangThaiNode();

        /// <summary>Chuyen chuoi sang so nguyen theo chuan InvariantCulture.</summary>
        private static bool DocNguyen(string s, out int val)
        {
            return int.TryParse(s, NumberStyles.Integer, CultureInfo.InvariantCulture, out val);
        }

        /// <summary>Chuyen chuoi sang so thuc theo chuan dau cham thap phan InvariantCulture.</summary>
        private static bool DocThuc(string s, out double val)
        {
            return double.TryParse(s, NumberStyles.Float, CultureInfo.InvariantCulture, out val);
        }

        /// <summary>Kiem tra dinh dang va phan tich chuoi TELEM,S1,...,S2,... thanh hai node S1, S2.</summary>
        public static bool PhanTich(string dong, out DuLieuGiamSat kq)
        {
            kq = null;
            if (string.IsNullOrWhiteSpace(dong))
            {
                return false;
            }

            string[] t = dong.Trim().Split(',');
            if (t.Length < SO_TRUONG_TELEM || t[0] != "TELEM" || t[1] != "S1" || t[6] != "S2")
            {
                return false;
            }

            DuLieuGiamSat goi = new DuLieuGiamSat();
            int n;
            double f;

            if (DocNguyen(t[2], out n)) { goi.S1.Online = (n != 0); }
            if (DocThuc(t[3], out f))   { goi.S1.Rpm = f; }
            if (DocThuc(t[4], out f))   { goi.S1.Pwm = f; }
            if (DocNguyen(t[5], out n)) { goi.S1.Led = n; }

            if (DocNguyen(t[7], out n))  { goi.S2.Online = (n != 0); }
            if (DocThuc(t[8], out f))    { goi.S2.Rpm = f; }
            if (DocThuc(t[9], out f))    { goi.S2.Pwm = f; }
            if (DocNguyen(t[10], out n)) { goi.S2.NhietDo = n; }
            if (DocNguyen(t[11], out n)) { goi.S2.DoAm = n; }

            kq = goi;
            return true;
        }
    }

    /// <summary>Goi chan doan phan cung CAN (CANDIAG) giai ma tu ESP32 Master.</summary>
    public class DuLieuChanDoan
    {
        public string State = "--";
        public int Tec;
        public int Rec;
        public int Berr;
        public int TxFail;
        public int TxOk;
        public int TxErr;
        public int Rx;
        public string LastId = "--";

        /// <summary>Phan tich chuoi CANDIAG,state=...,tec=...,rec=...,berr=...,tx_fail=...,tx_ok=...,tx_err=...,rx=...,last=...</summary>
        public static bool PhanTich(string dong, out DuLieuChanDoan kq)
        {
            kq = null;
            if (string.IsNullOrWhiteSpace(dong))
            {
                return false;
            }

            string trimmed = dong.Trim();
            if (trimmed.StartsWith("CANDIAG,", StringComparison.Ordinal) == false)
            {
                return false;
            }

            DuLieuChanDoan d = new DuLieuChanDoan();
            string[] parts = trimmed.Split(',');
            int val;

            for (int i = 1; i < parts.Length; i++)
            {
                string p = parts[i];
                int eq = p.IndexOf('=');
                if (eq <= 0)
                {
                    continue;
                }

                string key = p.Substring(0, eq).Trim();
                string raw = p.Substring(eq + 1).Trim();

                if (key == "state")        { d.State = raw; }
                else if (key == "last")    { d.LastId = raw; }
                else if (int.TryParse(raw, NumberStyles.Integer, CultureInfo.InvariantCulture, out val))
                {
                    if (key == "tec")          { d.Tec = val; }
                    else if (key == "rec")     { d.Rec = val; }
                    else if (key == "berr")    { d.Berr = val; }
                    else if (key == "tx_fail") { d.TxFail = val; }
                    else if (key == "tx_ok")   { d.TxOk = val; }
                    else if (key == "tx_err")  { d.TxErr = val; }
                    else if (key == "rx")      { d.Rx = val; }
                }
            }

            kq = d;
            return true;
        }
    }
}
