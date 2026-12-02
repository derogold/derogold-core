"""Explicit experimental envelope backend; baseline files remain unchanged."""
import runpy,sys
from pathlib import Path
import raw_archive_envelope
from fast_archive_envelope import decode_envelope
raw_archive_envelope.decode_envelope=decode_envelope
baseline=Path(__file__).with_name("reconstruct_raw_outputs.py")
sys.argv[0]=str(baseline)
runpy.run_path(str(baseline),run_name="__main__")
