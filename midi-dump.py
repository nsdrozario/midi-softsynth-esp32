import pretty_midi
import sys

# https://stackoverflow.com/a/53808695
def to_c_array(values, ctype="float", name="table", formatter=str, colcount=8):
    # apply formatting to each element
    values = [formatter(v) for v in values]

    # split into rows with up to `colcount` elements per row
    rows = [values[i:i+colcount] for i in range(0, len(values), colcount)]

    # separate elements with commas, separate rows with newlines
    body = ',\n    '.join([', '.join(r) for r in rows])

    # assemble components into the complete string
    return '{} {}[] = {{\n    {}}};'.format(ctype, name, body)

def main(argc, argv):
    if argc < 2:
        print("usage: py midi-dump.py [file.mid]")
        exit(0)
    
    data = pretty_midi.PrettyMIDI(argv[1])
    data.estimate_tempo()
    note_on = []
    note_off = []
    for instrument in data.instruments:
        if not instrument.is_drum:
            for note in instrument.notes:
                note_on.append((note.pitch, note.start))
                note_off.append((note.pitch, note.end))
    note_on = sorted(note_on, key=lambda x:x[1])
    note_off = sorted(note_off, key=lambda x:x[1])
    print(
        "struct event_note {\n" +
        "   unsigned char pitch;\n" +
        "   float time;\n" +
        "};\n"
    )
    print("event_note events_note_on[] = {")
    for e in note_on:
        print("{" + str(e[0]) + "," + str(e[1]) + "f}", end=",")
    print("};")
    print("event_note events_note_off[] = {")
    for e in note_off:
        print("{" + str(e[0]) + "," + str(e[1]) + "f}", end=",")
    print("};")
    print("const unsigned long size_note_on = ", end="")
    print(len(note_on),end=";\n")
    print("const unsigned long size_note_off = ", end="")
    print(len(note_off),end=";\n")
    
if __name__=='__main__':  
    main(len(sys.argv), sys.argv)
