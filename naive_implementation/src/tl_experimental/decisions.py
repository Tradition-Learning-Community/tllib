"""Local choice adapter; policies and evidence remain explicit."""
from dataclasses import dataclass
from .objects import Principle, Value


@dataclass(frozen=True)
class LocalDecision:
    propose: object
    choose: object

    def __call__(self, system, next_request, result, examination):
        actor = next_request.disciple_id
        principles = tuple(system.objects_for(actor, Principle))
        values = tuple(system.objects_for(actor, Value))
        options = tuple(self.propose(next_request, result, examination, principles, values))
        choice = self.choose(options, result, examination, principles, values)
        if choice is not None and not any(choice is option for option in options):
            raise ValueError("Choose an offered request or stop")
        return choice
