# sampleFolder.c notes

Prev and Next through a sample's folder, used by OneShot's and UltraAlike's panels.

## §1 Paths
A path from the file browser may use / or \ on Windows, so a file's name starts after whichever comes last. Folder
listings are joined with /, which Windows takes.

## §2 The folder
One folder is kept, listed, for all of a plug-in's instances: up to 4096 names of files SynthLib's sampler can read,
sorted with letter case aside. It is listed again only when a path in another folder is asked about, so a file added
meanwhile is not seen until then. Main thread only. `sample_folder_file()` takes a place from 0 to one less than
`sample_folder_count()`, and gives the whole path.
