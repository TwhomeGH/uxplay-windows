"""文件測試的記憶體檔案系統入口；不重設或清理任何磁碟工作區。"""
import sys
from pathlib import Path

# 套件可安裝在環境內，或沿用專案固定的測試相依目錄。
try:
    from pyfakefs.fake_filesystem_unittest import Patcher
except ModuleNotFoundError as error:
    if error.name != "pyfakefs":
        raise
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "build/Testing/python-deps"))
    try:
        from pyfakefs.fake_filesystem_unittest import Patcher
    except ModuleNotFoundError as dependency_error:
        raise ImportError(
            "Install documentation test dependencies: "
            "python -m pip install --target build/Testing/python-deps -r Testing/requirements-docs.txt"
        ) from dependency_error
