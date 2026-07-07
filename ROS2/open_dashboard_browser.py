import argparse
import shutil
import subprocess
import sys
import webbrowser


DEFAULT_URL = "http://120.76.158.115:8000/pi"


def parse_args():
    parser = argparse.ArgumentParser(
        description="Open the VOIDE dashboard in a browser on Raspberry Pi."
    )
    parser.add_argument(
        "--url",
        default=DEFAULT_URL,
        help="Dashboard URL, for example http://120.76.158.115:8000/pi",
    )
    parser.add_argument(
        "--browser",
        default="auto",
        help="Browser command to use. Default: auto",
    )
    parser.add_argument(
        "--kiosk",
        action="store_true",
        help="Open Chromium in kiosk mode.",
    )
    parser.add_argument(
        "--fullscreen",
        action="store_true",
        help="Open the browser in fullscreen mode.",
    )
    return parser.parse_args()


def pick_browser(preferred):
    if preferred and preferred != "auto":
        path = shutil.which(preferred)
        return path or preferred

    candidates = [
        "chromium-browser",
        "chromium",
        "google-chrome",
        "firefox",
        "xdg-open",
    ]
    for candidate in candidates:
        path = shutil.which(candidate)
        if path:
            return path
    return None


def build_command(browser, url, kiosk=False, fullscreen=False):
    browser_name = browser.lower()

    if "chromium" in browser_name or "chrome" in browser_name:
        command = [
            browser,
            "--noerrdialogs",
            "--disable-infobars",
            "--no-first-run",
            "--disable-session-crashed-bubble",
            "--password-store=basic",
        ]
        if kiosk:
            command.append("--kiosk")
        elif fullscreen:
            command.append("--start-fullscreen")
        else:
            command.append("--app=" + url)
            return command
        command.append(url)
        return command

    if "firefox" in browser_name:
        command = [browser]
        if fullscreen:
            command.append("--kiosk")
        command.append(url)
        return command

    return [browser, url]


def main():
    args = parse_args()
    browser = pick_browser(args.browser)

    if browser is None:
        if webbrowser.open(args.url):
            print(f"Opened {args.url} with Python webbrowser")
            return 0
        print("No browser found. Please install chromium-browser or chromium.")
        return 1

    command = build_command(
        browser=browser,
        url=args.url,
        kiosk=args.kiosk,
        fullscreen=args.fullscreen,
    )

    try:
        subprocess.Popen(command)
    except OSError as exc:
        print(f"Failed to start browser: {exc}")
        return 1

    print("Browser launch command:")
    print(" ".join(command))
    return 0


if __name__ == "__main__":
    sys.exit(main())
