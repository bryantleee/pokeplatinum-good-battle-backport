"""Build an animation archive beside its destination and install it on success."""
from contextlib import contextmanager
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile


@contextmanager
def write_zip(destination):
    destination = Path(destination)
    with TemporaryDirectory(dir=destination.parent) as staging:
        path = Path(staging) / destination.name
        with ZipFile(path, "w") as archive:
            yield archive
        path.replace(destination)
