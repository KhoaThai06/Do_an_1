using System;
using System.Windows.Forms;

namespace MotorControlDashboard
{
    /// <summary>Diem khoi chay ung dung PC Dashboard dieu khien he thong CAN Bus qua Wi-Fi.</summary>
    public static class Program
    {
        /// <summary>Kich hoat giao dien WinForms va mo cua so dieu khien chinh.</summary>
        [STAThread]
        public static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new FormChinh());
        }
    }
}
