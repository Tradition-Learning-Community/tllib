"""Class-homogeneous messages retaining original observation identifiers."""
from tl_experimental import Message

def class_messages(operations, ids):
    ids = tuple(map(int, ids))
    if not ids or len(set(ids)) != len(ids):
        raise ValueError("Distinct training identifiers required")
    with operations.report.operation("constitute class messages"):
        images, labels = operations.repository.training(ids)
        operations.report.access(ids)
        groups = {}
        for identifier, image, label in zip(ids, images, labels):
            groups.setdefault(int(label), []).append((identifier, image.copy(), int(label)))
        return tuple(Message(tuple(rows), source="Fashion-MNIST training")
                     for _, rows in sorted(groups.items()))
