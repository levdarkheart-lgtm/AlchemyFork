#!/usr/bin/env python3
"""Compile the live trust decisions with the viewer's URI/regex libraries and controlled UI inputs."""
import argparse
from pathlib import Path

VIEWER = Path(__file__).resolve().parent.parent


def extract(filename, signature, closing="\n}"):
    source = (VIEWER / filename).read_text()
    start = source.index(signature)
    return source[start:source.index(closing, start) + len(closing)]


def ordered(filename, *statements):
    source = (VIEWER / filename).read_text()
    pos = 0
    for statement in statements:
        pos = source.index(statement, pos) + len(statement)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--emit-source", type=Path, required=True)
    args = parser.parse_args()

    # The formatter consumes the flag while building styled text.
    ordered("lltoastnotifypanel.cpp", "isNotificationContentTrusted(mNotification)",
            "mTextBox->setContentTrusted(is_content_trusted)", "mTextBox->setValue(mNotification->getMessage())")
    ordered("lltoastscripttextbox.cpp", "isNotificationContentTrusted(notification)",
            "mInfoText->setContentTrusted(is_content_trusted)", "mInfoText->setValue(notification->getMessage())",
            "pMessageText->setContentTrusted(is_content_trusted)", "pMessageText->appendText(message")

    fixture = (VIEWER / "tests/url_notification_trust_fixture.cpp").read_text()
    fixture = fixture.replace("// @AGENT_POLICY@", extract("llagenthandler.cpp", "    virtual bool canHandleUntrusted(", "\n    }"))
    fixture = fixture.replace("// @PRODUCTION_BODIES@", "\n\n".join([
        extract("llweb.cpp", "bool LLWeb::useExternalBrowser("),
        extract("llcommandhandler.cpp", "bool LLCommandHandlerRegistry::dispatch("),
        extract("lltoastpanel.cpp", "bool LLToastPanel::isNotificationContentTrusted("),
    ]))
    args.emit_source.write_text(fixture)


if __name__ == "__main__":
    main()
