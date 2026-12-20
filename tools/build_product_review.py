#!/usr/bin/env python3
"""Stage 8B.7 build-only; reuse the W5.4 structural qualification gate."""
import sys
import build_wifi_qualification as qualification

if __name__ == '__main__':
    qualification.STAGE = '8B.7'
    sys.exit(qualification.main())
