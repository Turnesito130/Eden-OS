using System.Diagnostics;
using System.Drawing;
using System.Text.Json;
using Microsoft.Web.WebView2.Core;
using Microsoft.Web.WebView2.WinForms;

namespace Eden.DesktopHost;

internal sealed class EdenHostForm : Form
{
    private readonly WebView2 _desktopView = new() { Dock = DockStyle.Fill };
    private readonly Panel _googleSurface = new()
    {
        Visible = false,
        BackColor = Color.White,
        BorderStyle = BorderStyle.None
    };

    private WebView2? _googleView;
    private CoreWebView2Environment? _environment;
    private bool _initializing;

    public EdenHostForm()
    {
        Text = "Eden-OS";
        StartPosition = FormStartPosition.CenterScreen;
        WindowState = FormWindowState.Maximized;
        MinimumSize = new Size(900, 600);
        Controls.Add(_desktopView);
        Controls.Add(_googleSurface);
        _googleSurface.BringToFront();
        Load += InitializeEdenAsync;
        Resize += (_, _) =>
        {
            if (_googleSurface.Visible)
                _googleSurface.BringToFront();
        };
    }

    private async void InitializeEdenAsync(object? sender, EventArgs e)
    {
        if (_initializing) return;
        _initializing = true;

        try
        {
            var profile = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                "EdenOS", "WebView2");
            Directory.CreateDirectory(profile);

            _environment = await CoreWebView2Environment.CreateAsync(null, profile);
            await _desktopView.EnsureCoreWebView2Async(_environment);

            var siteRoot = Path.Combine(AppContext.BaseDirectory, "EdenSite");
            if (!Directory.Exists(siteRoot))
                throw new DirectoryNotFoundException("No se encontró la carpeta EdenSite junto a la aplicación.");

            _desktopView.CoreWebView2.SetVirtualHostNameToFolderMapping(
                "eden.local", siteRoot, CoreWebView2HostResourceAccessKind.Allow);
            _desktopView.CoreWebView2.Settings.AreDefaultContextMenusEnabled = true;
            _desktopView.CoreWebView2.Settings.IsStatusBarEnabled = false;
            _desktopView.CoreWebView2.Settings.IsZoomControlEnabled = true;
            _desktopView.CoreWebView2.WebMessageReceived += HandleDesktopMessage;

            var configuredUrl = Environment.GetEnvironmentVariable("EDEN_OS_URL");
            var startUrl = string.IsNullOrWhiteSpace(configuredUrl)
                ? "https://eden.local/index.html"
                : configuredUrl.Trim();

            if (!Uri.TryCreate(startUrl, UriKind.Absolute, out var uri) ||
                (!IsSafeWebUrl(uri.AbsoluteUri) &&
                 !(uri.Scheme == Uri.UriSchemeHttp && uri.IsLoopback && string.IsNullOrEmpty(uri.UserInfo))))
                throw new InvalidOperationException("EDEN_OS_URL debe ser HTTPS (HTTP solo se permite en localhost durante desarrollo).");

            // The desktop shell must not be navigated away to an arbitrary website or local scheme.
            var appOrigin = uri.GetLeftPart(UriPartial.Authority);
            _desktopView.CoreWebView2.NavigationStarting += (_, args) =>
            {
                if (!Uri.TryCreate(args.Uri, UriKind.Absolute, out var target) ||
                    !string.Equals(target.GetLeftPart(UriPartial.Authority), appOrigin, StringComparison.OrdinalIgnoreCase) ||
                    (!IsSafeWebUrl(target.AbsoluteUri) &&
                     !(target.Scheme == Uri.UriSchemeHttp && target.IsLoopback && string.IsNullOrEmpty(target.UserInfo))))
                    args.Cancel = true;
            };

            _desktopView.CoreWebView2.Navigate(uri.AbsoluteUri);
        }
        catch (Exception ex)
        {
            MessageBox.Show(
                "Eden-OS no ha podido iniciar el motor web de Windows.\n\n" +
                ex.Message + "\n\nSi falta el componente WebView2 Runtime, puedes instalarlo desde Microsoft.",
                "Eden-OS · No se pudo iniciar",
                MessageBoxButtons.OK,
                MessageBoxIcon.Warning);

            try
            {
                Process.Start(new ProcessStartInfo(
                    "https://developer.microsoft.com/microsoft-edge/webview2/")
                { UseShellExecute = true });
            }
            catch { /* El aviso anterior sigue siendo suficiente. */ }

            Close();
        }
    }

    private async void HandleDesktopMessage(object? sender, CoreWebView2WebMessageReceivedEventArgs e)
    {
        try
        {
            using var document = JsonDocument.Parse(e.WebMessageAsJson);
            var message = document.RootElement;
            if (!message.TryGetProperty("type", out var type) ||
                type.GetString() != "eden-google-surface")
                return;

            var action = message.TryGetProperty("action", out var actionValue)
                ? actionValue.GetString()
                : null;

            if (action == "hide")
            {
                _googleSurface.Visible = false;
                return;
            }

            SetGoogleBounds(message);

            if (action == "back")
            {
                if (_googleView?.CoreWebView2?.CanGoBack == true)
                    _googleView.CoreWebView2.GoBack();
                return;
            }
            if (action == "forward")
            {
                if (_googleView?.CoreWebView2?.CanGoForward == true)
                    _googleView.CoreWebView2.GoForward();
                return;
            }
            if (action == "reload")
            {
                _googleView?.CoreWebView2?.Reload();
                return;
            }

            if (action == "show" || action == "navigate")
            {
                await EnsureGoogleViewAsync();
                _googleSurface.Visible = true;
                _googleSurface.BringToFront();

                if (message.TryGetProperty("url", out var urlValue))
                {
                    var url = urlValue.GetString();
                    if (IsSafeWebUrl(url) && _googleView?.CoreWebView2 is not null)
                        _googleView.CoreWebView2.Navigate(url!);
                }
            }
            else if (action == "rect" && _googleView is not null)
            {
                _googleSurface.Visible = true;
                _googleSurface.BringToFront();
            }
        }
        catch (Exception ex)
        {
            Debug.WriteLine("Eden native web surface: " + ex);
        }
    }

    private void SetGoogleBounds(JsonElement message)
    {
        var left = ReadNumber(message, "left", 0);
        var top = ReadNumber(message, "top", 0);
        var width = ReadNumber(message, "width", 0);
        var height = ReadNumber(message, "height", 0);

        var x = Math.Clamp((int)Math.Round(left), 0, Math.Max(0, ClientSize.Width - 120));
        var y = Math.Clamp((int)Math.Round(top), 0, Math.Max(0, ClientSize.Height - 100));
        var w = Math.Clamp((int)Math.Round(width), 120, Math.Max(120, ClientSize.Width - x));
        var h = Math.Clamp((int)Math.Round(height), 100, Math.Max(100, ClientSize.Height - y));

        _googleSurface.Bounds = new Rectangle(x, y, w, h);
    }

    private static double ReadNumber(JsonElement message, string property, double fallback)
    {
        return message.TryGetProperty(property, out var value) && value.TryGetDouble(out var number)
            ? number
            : fallback;
    }

    private async Task EnsureGoogleViewAsync()
    {
        if (_googleView is not null || _environment is null) return;

        _googleView = new WebView2 { Dock = DockStyle.Fill };
        _googleSurface.Controls.Add(_googleView);
        await _googleView.EnsureCoreWebView2Async(_environment);

        _googleView.CoreWebView2.Settings.AreDefaultContextMenusEnabled = true;
        _googleView.CoreWebView2.Settings.IsStatusBarEnabled = false;
        _googleView.CoreWebView2.Settings.IsZoomControlEnabled = true;

        // Camera, microphone, location and notifications stay denied until Eden
        // has a real per-site permission UI and a persistent user grant model.
        _googleView.CoreWebView2.PermissionRequested += (_, args) =>
        {
            args.State = CoreWebView2PermissionState.Deny;
            args.Handled = true;
        };

        // Los enlaces que piden una ventana nueva continúan dentro de la superficie de Google.
        _googleView.CoreWebView2.NewWindowRequested += (_, args) =>
        {
            args.Handled = true;
            if (IsSafeWebUrl(args.Uri))
                _googleView.CoreWebView2.Navigate(args.Uri);
        };

        // La superficie web solo navega a páginas web; nunca a esquemas locales o ejecutables.
        _googleView.CoreWebView2.NavigationStarting += (_, args) =>
        {
            if (!IsSafeWebUrl(args.Uri))
                args.Cancel = true;
        };
    }

    private static bool IsSafeWebUrl(string? value)
    {
        return Uri.TryCreate(value, UriKind.Absolute, out var uri) &&
               uri.Scheme == Uri.UriSchemeHttps &&
               string.IsNullOrEmpty(uri.UserInfo) &&
               !string.IsNullOrWhiteSpace(uri.Host);
    }
}