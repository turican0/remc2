using System;
using WixSharp;
using WixSharp.UI.Forms;

namespace WixSharpSetup
{
    // the enhanced assets of Magic Carpet 1 / Hidden Worlds: MC1HIGHTEX (enhancedassets/MC1/graphics/high-res) and
    // MC1FIXEDMENUGRAPHICS (enhancedassets/MC1/graphics/fixed/menu)
    public partial class EnhancedDataMc1Dialog : ManagedForm
    {
        public EnhancedDataMc1Dialog()
        {
            InitializeComponent();
        }

        bool IsYes(string property)
        {
            return !string.IsNullOrWhiteSpace(Runtime.Session[property]) && Runtime.Session[property].Equals("yes", StringComparison.InvariantCultureIgnoreCase);
        }

        void dialog_Load(object sender, EventArgs e)
        {
            Text = "[ProductName] Setup";

            this.chkInstallTextures.Checked = IsYes("MC1HIGHTEX");
            this.chkFixedMenuGraphics.Checked = IsYes("MC1FIXEDMENUGRAPHICS");

            //resolve all Control.Text cases with embedded MSI properties (e.g. 'ProductName') and *.wxl file entries
            base.Localize();
        }

        void back_Click(object sender, EventArgs e)
        {
            Shell.GoPrev();
        }

        void next_Click(object sender, EventArgs e)
        {
            Runtime.Session["MC1HIGHTEX"] = (chkInstallTextures.Checked ? "yes" : "no");
            Runtime.Session["MC1FIXEDMENUGRAPHICS"] = (chkFixedMenuGraphics.Checked ? "yes" : "no");
            Shell.GoNext();
        }

        void cancel_Click(object sender, EventArgs e)
        {
            Shell.Cancel();
        }
    }
}
