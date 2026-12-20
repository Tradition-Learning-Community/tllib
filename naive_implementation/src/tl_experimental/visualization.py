"""Optional visual views of recorded TL activity, independent of the engine."""
from .reporting import select_results


def metric_figure(report, metric, **filters):
    import plotly.graph_objects as go
    rows = select_results(report, **filters)
    fig = go.Figure()
    for actor, practice in dict.fromkeys((r["disciple"], r["practice"]) for r in rows):
        points = [r for r in rows if r["disciple"] == actor and r["practice"] == practice]
        fig.add_scatter(x=list(range(1, len(points)+1)),
                        y=[r["metrics"].get(metric) for r in points],
                        customdata=[r["id"] for r in points],
                        mode="lines+markers", connectgaps=False,
                        name=f"{actor} / {practice}")
    fig.update_layout(title=metric, xaxis_title="Recorded activity index",
                      yaxis_title=metric)
    return fig


def lineage_figure(report):
    import networkx as nx
    import plotly.graph_objects as go
    graph = nx.DiGraph()
    names = {a["id"]: a["name"] for a in report["participants"]}
    graph.add_nodes_from(names)
    graph.add_edges_from(report["filiations"])
    pos = nx.spring_layout(graph, seed=42)
    fig = go.Figure()
    for source, target in graph.edges:
        x, y = pos[source]
        tx, ty = pos[target]
        fig.add_annotation(x=tx, y=ty, ax=x, ay=y, xref="x", yref="y",
                           axref="x", ayref="y", showarrow=True, arrowhead=2)
    fig.add_scatter(x=[pos[n][0] for n in graph], y=[pos[n][1] for n in graph],
                    text=[names.get(n, n) for n in graph], customdata=list(graph),
                    mode="markers+text", textposition="top center")
    fig.update_layout(title="Historical recruitment links (not generation levels)",
                      showlegend=False, xaxis_visible=False, yaxis_visible=False)
    return fig


def activity_figure(report):
    import plotly.express as px
    rows = report.get("events", [])
    return px.scatter(x=[r["timestamp"] for r in rows],
                      y=[r["operation"] for r in rows],
                      hover_name=[", ".join(r["subjects"]) for r in rows],
                      labels={"x": "Recorded time", "y": "Event"},
                      title="TL activity history")


def cost_figure(report):
    import plotly.graph_objects as go
    sessions = report["sessions"]
    fig = go.Figure()
    for key in ("wall_seconds", "cpu_seconds"):
        fig.add_bar(name=key, x=[s["id"] for s in sessions],
                    y=[s["cost"][key] for s in sessions])
    fig.update_layout(barmode="group", title="Summed activity time by session",
                      yaxis_title="Seconds")
    return fig
