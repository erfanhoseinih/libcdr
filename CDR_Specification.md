# CDR File Format Specification

CDR is a File format used by CorelDRAW vector graphics editor since 1989 until today. Authors did not release any public description of the format. This is the "unofficial" specification.

Several groups have claimed, that they have parsed the CDR format (libcdr, sK1 Project). However, instead of publishing a clear description, they force users into utilizing their software tools, which they created. This is the first human-readable description of the CDR format.

There are two categories of CDR files:
- Start with `WL`: Old Format - used before 1992
- Start with `RIFF`: RIFF Format - used after 1992

# Old Format
- starts with ASCII bytes `WL` 0 .. 2
- starts with ASCII bytes `RIFF` 3 .. 12

 