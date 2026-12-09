"""Command-line diagnostics for the installed tllib package."""

import argparse

from . import get_version, show_config


def main() -> None:
    parser = argparse.ArgumentParser(description="Tradition Learning Library")
    options = parser.add_mutually_exclusive_group()
    options.add_argument("--version", action="version", version=get_version())
    options.add_argument("--info", action="store_true", help="show installed package information")
    args = parser.parse_args()
    if args.info:
        show_config()
    else:
        parser.print_help()


if __name__ == "__main__":
    main()
