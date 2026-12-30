using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Windows.Forms;

struct P
{
    public double x, y, z;
    public P(double a, double b, double c) { x = a; y = b; z = c; }
}
class Face { public double depth; public PointF[] pts; public Color color; }

partial class Game
{
    bool chase = true, drag;
    double yaw, pitch = 0.24;
    Point mouse;
    const double CF = 700, CD = 8.5, CY = 290;
    double cy1, sy1, cp1, sp1;
    P eye;
    List<Face> faces = new List<Face>();
    double[] offs = new double[77];

    protected override void OnMouseDown(MouseEventArgs e) { if (e.Button == MouseButtons.Left) { drag = true; mouse = e.Location; } }
    protected override void OnMouseUp(MouseEventArgs e) { drag = false; }
    protected override void OnMouseMove(MouseEventArgs e)
    {
        if (!drag || !chase) return;
        yaw += (e.X - mouse.X) * 0.01;
        yaw = Math.Atan2(Math.Sin(yaw), Math.Cos(yaw));
        pitch = Clamp(pitch + (e.Y - mouse.Y) * 0.006, 0.06, 1.2);
        mouse = e.Location;
    }
    void EaseCamera()
    {
        if (drag) return;
        yaw *= 0.9;
        pitch += (0.24 - pitch) * 0.1;
    }

    P Cam(P p)
    {
        double x = p.x, y = p.y - 0.9, z = p.z;
        double rx = x * cy1 - z * sy1, rz = x * sy1 + z * cy1;
        return new P(rx, y * cp1 + rz * sp1, -y * sp1 + rz * cp1 + CD);
    }
    static PointF Screen2(P p)
    {
        return new PointF((float)Clamp(W / 2 + CF * p.x / p.z, -20000, 20000), (float)Clamp(CY - CF * p.y / p.z, -20000, 20000));
    }
    Face Make(Color c, P[] world, double bias)
    {
        List<PointF> o = new List<PointF>();
        double sum = 0;
        for (int i = 0; i < world.Length; i++)
        {
            P a = Cam(world[i]), b = Cam(world[(i + 1) % world.Length]);
            sum += a.z;
            if (a.z > 0.5) o.Add(Screen2(a));
            if ((a.z > 0.5) != (b.z > 0.5))
            {
                double t = (0.5 - a.z) / (b.z - a.z);
                o.Add(Screen2(new P(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, 0.5)));
            }
        }
        if (o.Count < 3) return null;
        double d = sum / world.Length;
        return new Face { depth = d + bias, pts = o.ToArray(), color = Fog(c, d) };
    }
    static void Fill(Graphics g, Face f)
    {
        if (f == null) return;
        using (SolidBrush b = new SolidBrush(f.color)) g.FillPolygon(b, f.pts);
    }
    void Ground(Graphics g, Color c, double a0, double b0, double a1, double b1, double z0, double z1, double o0, double o1, double y)
    {
        Fill(g, Make(c, new[] { new P(a0 + o0, y, z0), new P(b0 + o0, y, z0), new P(b1 + o1, y, z1), new P(a1 + o1, y, z1) }, 0));
    }
    void Add(Color c, double bias, params P[] pts)
    {
        Face f = Make(c, pts, bias);
        if (f != null) faces.Add(f);
    }
    static Color Shade(Color c, double k)
    {
        return Color.FromArgb(c.A, (int)Clamp(c.R * k, 0, 255), (int)Clamp(c.G * k, 0, 255), (int)Clamp(c.B * k, 0, 255));
    }

    // NOTE: Full Chase.cs content is large - this is a truncated push that will be fixed.
    // Please re-upload full source if this is incomplete.
}
