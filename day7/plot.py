import pandas as pd
import plotly.express as px

df = pd.read_csv("points.csv", header=None, names=["tag", "x", "y"])

fig = px.scatter(df, x="x", y="y", text="tag")
fig.update_traces(textposition="top center")
fig.update_layout(
    xaxis=dict(showgrid=True),  # dtick sets grid spacing
    yaxis=dict(showgrid=True),
)
fig.show()
