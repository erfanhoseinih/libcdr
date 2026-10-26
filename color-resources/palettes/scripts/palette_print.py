#!/usr/bin/env python3

import os
import xml.etree.ElementTree as ET

ROOT_DIR = "."

for root, _, files in os.walk(ROOT_DIR):
    for filename in files:
        if not filename.lower().endswith(".xml"):
            continue

        filepath = os.path.join(root, filename)

        try:
            for event, elem in ET.iterparse(filepath, events=("start",)):
                if elem.tag.split("}")[-1] == "palette":
                    attrs = " ".join(
                        f'{key}="{value}"'
                        for key, value in elem.attrib.items()
                    )

                    print(f"<palette {attrs}>")

        except (ET.ParseError, OSError) as e:
            print(f"[ERROR] {filepath}: {e}")