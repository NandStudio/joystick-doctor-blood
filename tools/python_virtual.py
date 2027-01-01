"""Opens the Python app from source with its virtual controller on. Used by measure.ps1.

Hiding the real controller is left out: it would change the HidHide settings of this PC,
and the controller being measured is a virtual one.
"""

import sys

sys.path.insert(0, sys.argv.pop(1))

from PySide6.QtCore import QTimer  # noqa: E402

import main  # noqa: E402
from ui.controller import AppController  # noqa: E402

AppController._hide_physical = lambda self, identity: ""
attach = AppController.attach_window


def attach_and_start(self, window):
    attach(self, window)
    timer = QTimer(self)

    def start():
        if self._pump is not None and not self._virtual_on:
            timer.stop()
            self.toggleVirtual()

    timer.timeout.connect(start)
    timer.start(200)


AppController.attach_window = attach_and_start
main.main()
