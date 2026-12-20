"""Run with streamlit run .../monitor.py -- /path/to/report.json."""
import json
import sys
from pathlib import Path
from tl_experimental.reporting import select_results, summarize_results
from tl_experimental.visualization import metric_figure, lineage_figure, activity_figure, cost_figure, event_views, comparison_figure


def main():
    import streamlit as st
    st.set_page_config(page_title="TL Experimental Monitor", layout="wide")
    st.title("TL Experimental Monitor")
    path = st.sidebar.text_input("Report JSON", sys.argv[1] if len(sys.argv) > 1 else "")
    st.sidebar.button("Refresh")
    journal = st.sidebar.text_input("Live event journal (JSONL)")
    if journal:
        @st.fragment(run_every="2s")
        def live():
            try:
                with Path(journal).open(encoding="utf-8") as stream:
                    events = []
                    for line in stream:
                        if not line.endswith("\n"):
                            break
                        events.append(json.loads(line))
            except (OSError, ValueError) as exc:
                st.warning(str(exc))
                return
            st.subheader("Live activity")
            st.metric("Recorded events", len(events))
            st.plotly_chart(activity_figure({"events": events[-500:]}), use_container_width=True)
            st.dataframe(events[-100:][::-1])
            views = event_views(events)
            st.plotly_chart(lineage_figure(views), use_container_width=True)
            st.subheader("Object circulation and transformations")
            st.dataframe(views["flows"][-100:])
            st.subheader("Heritage development")
            st.dataframe(views["heritage"][-100:])
        live()
    if not path:
        st.info("Select an exported report.")
        return
    try:
        report = json.loads(Path(path).read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        st.error(str(exc))
        return
    st.caption("Recorded observations; no inferred scientific qualification.")
    names = {p["id"]: p["name"] for p in report["participants"]}
    actor = st.sidebar.selectbox("Disciple", [None] + list(dict.fromkeys(r["disciple"] for r in report["results"])),
                                 format_func=lambda v: names.get(v, v) if v else "All")
    practice = st.sidebar.selectbox("Practice", [None] + list(dict.fromkeys(r["practice"] for r in report["results"])))
    filters = {"disciple": actor, "practice": practice}
    rows = select_results(report, **filters)
    overview, learning, lineage, heritage, history = st.tabs(["Overview", "Learning", "Filiation", "Heritage", "History"])
    with overview:
        st.json(summarize_results(rows))
        st.plotly_chart(cost_figure(report), use_container_width=True)
        st.dataframe(report["participants"])
        st.dataframe(report.get("community_participations", []))
        st.dataframe(report.get("collaborations", []))
    with learning:
        metrics = sorted({k for r in rows for k in r["metrics"]})
        if metrics:
            metric = st.selectbox("Recorded metric", metrics)
            st.plotly_chart(metric_figure(report, metric, **filters), use_container_width=True)
        st.dataframe(rows)
        st.dataframe(report.get("observations", []))
    with lineage:
        st.plotly_chart(lineage_figure(report), use_container_width=True)
        st.json({"cohorts": report["cohorts"], "generations": report["generations"]})
        st.dataframe(report.get("associations", []))
    with heritage:
        st.dataframe(report.get("contributions", []))
        st.dataframe(report.get("heritage_examinations", []))
        st.dataframe(report.get("heritage_uses", []))
    comparison = st.sidebar.file_uploader("Comparison reports", type=["json"], accept_multiple_files=True)
    if comparison:
        reports = {"Current": report}
        for i, file in enumerate(comparison):
            reports[f"{i+1}: {file.name}"] = json.load(file)
        metrics = sorted({k for rep in reports.values() for row in rep["results"] for k in row["metrics"]})
        if metrics:
            metric = st.selectbox("Comparison metric", metrics)
            st.plotly_chart(comparison_figure(reports, metric), use_container_width=True)
    with history:
        st.plotly_chart(activity_figure(report), use_container_width=True)
        st.dataframe(report.get("events", []))


if __name__ == "__main__":
    main()

