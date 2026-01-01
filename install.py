import subprocess
import winreg
from pathlib import Path

glue = Path(__file__).parent / "glue_browser.exe"
if not glue.exists():
    subprocess.run(["make", "all"])


def register_browser(
    exe_path: Path,
    app_name: str = "MyCustomRouter",
    prog_id: str = "MyRouterHTML",
    application_name: str = "My Logic Router",
    application_description: str = "根据链接分发浏览器",
    url_protocols: tuple[str, ...] = ("http", "https", "pt-open-zed"),
):
    root = winreg.HKEY_CURRENT_USER

    try:
        app_path_key = (
            f"Software\\Microsoft\\Windows\\CurrentVersion\\App Paths\\{exe_path.name}"
        )
        with winreg.CreateKey(root, app_path_key) as key:
            winreg.SetValueEx(key, "", 0, winreg.REG_SZ, str(exe_path.resolve()))

        capabilities_path = f"Software\\{app_name}\\Capabilities"
        with winreg.CreateKey(root, capabilities_path) as key:
            winreg.SetValueEx(
                key, "ApplicationName", 0, winreg.REG_SZ, application_name
            )
            winreg.SetValueEx(
                key, "ApplicationDescription", 0, winreg.REG_SZ, application_description
            )

        url_assoc_path = f"{capabilities_path}\\URLAssociations"
        with winreg.CreateKey(root, url_assoc_path) as key:
            for protocol in url_protocols:
                winreg.SetValueEx(key, protocol, 0, winreg.REG_SZ, prog_id)

        reg_apps_path = "Software\\RegisteredApplications"
        with winreg.OpenKey(root, reg_apps_path, 0, winreg.KEY_SET_VALUE) as key:
            winreg.SetValueEx(
                key, app_name, 0, winreg.REG_SZ, f"Software\\{app_name}\\Capabilities"
            )

        shell_cmd_path = f"Software\\Classes\\{prog_id}\\shell\\open\\command"
        with winreg.CreateKey(root, shell_cmd_path) as key:
            command = f'"{exe_path.resolve()}" "%1"'
            winreg.SetValueEx(key, "", 0, winreg.REG_SZ, command)

        for protocol in url_protocols:
            if protocol not in ("http", "https"):
                protocol_path = f"Software\\Classes\\{protocol}"
                with winreg.CreateKey(root, protocol_path) as key:
                    winreg.SetValueEx(key, "", 0, winreg.REG_SZ, f"URL:{protocol}")
                    winreg.SetValueEx(key, "URL Protocol", 0, winreg.REG_SZ, "")

                protocol_cmd_path = f"{protocol_path}\\shell\\open\\command"
                with winreg.CreateKey(root, protocol_cmd_path) as key:
                    command = f'"{exe_path.resolve()}" "%1"'
                    winreg.SetValueEx(key, "", 0, winreg.REG_SZ, command)

        print(
            "注册成功！现在请前往 'Windows 设置 -> 应用 -> 默认应用' 中选择你的程序。"
        )

    except Exception as e:
        print(f"发生错误: {e}")


register_browser(glue)
